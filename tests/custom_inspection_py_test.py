import copy
import json
from pathlib import Path

from promptbench_cv.cpp_core_adapter import CppCoreAdapter
from promptbench_cv.custom_inspection import (
    CustomInspectionError,
    parse_custom_inspection_json,
    run_custom_inspection,
)
from promptbench_cv.model_adapter import MockModelAdapter
from promptbench_cv.pipeline import PipelineError


PROJECT_ROOT = Path(__file__).resolve().parents[1]
FIXTURE_PATH = (
    PROJECT_ROOT / "data" / "evaluation" / "cases" / "TC-001.json"
)


def load_test_input():
    data = json.loads(FIXTURE_PATH.read_text(encoding="utf-8"))

    custom_input = parse_custom_inspection_json(
        json.dumps(data["agent_input"])
    )

    response = data["mock_responses"][0]["raw_response"]

    return custom_input, response


def test_custom_inspection_parsing():
    custom_input, _ = load_test_input()

    assert custom_input.inspection.inspection_id == "INSP-TC-001"
    assert "LEG-01" in custom_input.target_evidence
    assert len(custom_input.target_evidence["LEG-01"]) == 1

    print("[PASS] Custom inspection JSON parsed successfully.")


def test_malformed_json_rejected():
    try:
        parse_custom_inspection_json("{invalid json")
    except CustomInspectionError:
        pass
    else:
        raise AssertionError("Malformed JSON should be rejected.")

    print("[PASS] Malformed custom JSON rejected.")


def test_missing_target_assignment_rejected():
    custom_input, _ = load_test_input()

    data = {
        "inspection": {
            "inspection": {
                "inspection_id": custom_input.inspection.inspection_id
            },
            "targets": [],
            "evidence": [],
            "detections": [],
        },
        "target_evidence": [],
    }

    # A separate target-bearing inspection is needed to test
    # a missing assignment, so use the original fixture input.
    original = json.loads(
        FIXTURE_PATH.read_text(encoding="utf-8")
    )["agent_input"]

    original["target_evidence"] = []

    try:
        parse_custom_inspection_json(json.dumps(original))
    except CustomInspectionError:
        pass
    else:
        raise AssertionError(
            "Missing target assignment should be rejected."
        )

    print("[PASS] Missing target-evidence assignment rejected.")


def test_unknown_evidence_rejected():
    original = json.loads(
        FIXTURE_PATH.read_text(encoding="utf-8")
    )["agent_input"]

    original["target_evidence"][0]["evidence_ids"] = [
        "EV-DOES-NOT-EXIST"
    ]

    try:
        parse_custom_inspection_json(json.dumps(original))
    except CustomInspectionError:
        pass
    else:
        raise AssertionError(
            "Unknown evidence references should be rejected."
        )

    print("[PASS] Unknown evidence reference rejected.")


def test_successful_custom_agent_execution():
    custom_input, raw_response = load_test_input()

    result = run_custom_inspection(
        custom_input=custom_input,
        component_id="LEG-01",
        adapter=MockModelAdapter(raw_response),
        core_adapter=CppCoreAdapter(),
    )

    assert result.proposal.component_id == "LEG-01"
    assert result.core_result["validation"]["status"] == "VALID"
    assert "component_classification" in result.core_result

    print("[PASS] Custom proposal processed by C++ core.")


def test_invalid_inspection_rejected_before_model():
    custom_input, raw_response = load_test_input()

    invalid_input = copy.deepcopy(custom_input)
    invalid_input.inspection.inspection_id = " "

    adapter = MockModelAdapter(raw_response)

    try:
        run_custom_inspection(
            custom_input=invalid_input,
            component_id="LEG-01",
            adapter=adapter,
            core_adapter=CppCoreAdapter(),
        )
    except PipelineError:
        pass
    else:
        raise AssertionError(
            "Invalid inspection should be rejected."
        )

    assert adapter.call_count == 0

    print("[PASS] Invalid inspection rejected before model invocation.")


def test_malformed_model_proposal_rejected():
    custom_input, _ = load_test_input()

    try:
        run_custom_inspection(
            custom_input=custom_input,
            component_id="LEG-01",
            adapter=MockModelAdapter("not valid JSON"),
            core_adapter=CppCoreAdapter(),
        )
    except PipelineError:
        pass
    else:
        raise AssertionError(
            "Malformed model proposal should be rejected."
        )

    print("[PASS] Malformed model proposal rejected.")


if __name__ == "__main__":
    test_custom_inspection_parsing()
    test_malformed_json_rejected()
    test_missing_target_assignment_rejected()
    test_unknown_evidence_rejected()
    test_successful_custom_agent_execution()
    test_invalid_inspection_rejected_before_model()
    test_malformed_model_proposal_rejected()

    print("\nCustom inspection tests passed.")

