from promptbench_cv.models import (
    Inspection,
    TargetComponent,
    Evidence,
    Detection,
    TargetRole,
    VisibilityStatus,
    AssociationStatus,
    Classification,
)
from promptbench_cv.model_adapter import MockModelAdapter
from promptbench_cv.cpp_core_adapter import CppCoreAdapter
from promptbench_cv.contracts import ContractError
from promptbench_cv.pipeline import (
    run_agent,
    AgentRunResult,
    PipelineError,
    _parse_proposal,
)
import copy
import json

inspection = Inspection(
    inspection_id="INS-001",
    targets=[
        TargetComponent(
            component_id="LEG-01",
            role=TargetRole.PRIMARY,
            is_critical=True,
            visibility=VisibilityStatus.ADEQUATE,
            coverage_status=True,
            detector_capability=True,
        )
    ],
    evidence=[
        Evidence(
            evidence_id="EV-001",
            source_reference="images/leg-01.jpg",
            provenance="Synthetic inspection image",
        )
    ],
    detections=[
        Detection(
            detection_id="DET-001",
            defect_type="CORROSION",
            evidence_id="EV-001",
            associated_component_id="LEG-01",
            association_status=AssociationStatus.RESOLVED,
            candidate_component_ids=[],
        )
    ],
)


core_adapter = CppCoreAdapter()


def run_test(response, test_inspection=inspection):
    model_adapter = MockModelAdapter(response)

    result = run_agent(
        inspection=test_inspection,
        component_id="LEG-01",
        target_evidence=test_inspection.evidence,
        adapter=model_adapter,
        core_adapter=core_adapter,
    )

    return result, model_adapter


# Test 1: Valid proposal reaches the C++ core and is evaluated.

valid_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-001"],
    "reasoning_summary": "Visible corrosion is supported by the supplied evidence.",
    "unknown_reason": null
}
"""

result, model_adapter = run_test(valid_response)

assert isinstance(result, AgentRunResult)
assert isinstance(result.proposal.classification, Classification)
assert result.proposal.classification == Classification.PRESENT
assert result.proposal.component_id == "LEG-01"
assert result.proposal.evidence_references == ["EV-001"]

assert result.core_result["validation"]["status"] == "VALID"

assert result.core_result["validation"]["status"] == "VALID"

assert (result.core_result["component_classification"]["classification"] == "PRESENT")

print("[PASS] Valid proposal processed by C++ core")


# Test 2: Invalid evidence reference is rejected by the C++ core.

invalid_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-999"],
    "reasoning_summary": "The model supplied an unknown evidence reference.",
    "unknown_reason": null
}
"""

result, model_adapter = run_test(invalid_response)

assert isinstance(result, AgentRunResult)
assert result.proposal.evidence_references == ["EV-999"]

assert result.core_result["validation"]["status"] == "INVALID"
assert "classification" not in result.core_result

print("[PASS] Invalid proposal rejected by C++ core")


print("\nPipeline integration tests passed.")


# Test 3: Valid inspection passes admission and invokes the model.

result, model_adapter = run_test(valid_response)

assert isinstance(result, AgentRunResult)
assert model_adapter.call_count == 1

print("[PASS] Valid inspection passes pipeline admission")


# Test 4: Invalid inspection is rejected before model invocation.

invalid_inspection = copy.deepcopy(inspection)
invalid_inspection.inspection_id = "   "

model_adapter = MockModelAdapter(valid_response)

try:
    run_agent(
        inspection=invalid_inspection,
        component_id="LEG-01",
        target_evidence=invalid_inspection.evidence,
        adapter=model_adapter,
        core_adapter=core_adapter,
    )

    raise AssertionError(
        "Expected PipelineError for invalid inspection."
    )

except PipelineError as exc:
    assert "Inspection integrity validation failed" in str(exc)

assert model_adapter.call_count == 0

print("[PASS] Invalid inspection rejected before model invocation")


# --------------------------------------------------
# Stage 3.5.4.3B — Model response parsing
# --------------------------------------------------

def parse_valid_response(**overrides):
    data = {
        "classification": "PRESENT",
        "evidence_references": ["EV-001"],
        "reasoning_summary": "Visible corrosion is supported.",
        "unknown_reason": None,
    }
    data.update(overrides)

    return _parse_proposal(
        raw_response=json.dumps(data),
        inspection_id="INS-001",
        component_id="LEG-01",
    )


def expect_pipeline_error(description, operation):
    try:
        operation()
    except PipelineError:
        print(f"[PASS] {description}")
        return

    raise AssertionError(
        f"Expected PipelineError: {description}"
    )


# Test 5: Valid PRESENT response.

proposal = parse_valid_response()

assert proposal.classification == Classification.PRESENT
assert proposal.evidence_references == ["EV-001"]
assert proposal.unknown_reason is None
assert proposal.inspection_id == "INS-001"
assert proposal.component_id == "LEG-01"

print("[PASS] Valid PRESENT response parsed")


# Test 6: Valid ABSENT response.

proposal = parse_valid_response(
    classification="ABSENT",
)

assert proposal.classification == Classification.ABSENT

print("[PASS] Valid ABSENT response parsed")


# Test 7: Valid UNKNOWN response with a reason.

proposal = parse_valid_response(
    classification="UNKNOWN",
    evidence_references=[],
    unknown_reason="INSUFFICIENT_EVIDENCE",
)

assert proposal.classification == Classification.UNKNOWN
assert proposal.unknown_reason.value == "INSUFFICIENT_EVIDENCE"

print("[PASS] Valid UNKNOWN response parsed")


# Test 8: Invalid JSON.

expect_pipeline_error(
    "Malformed JSON rejected",
    lambda: _parse_proposal(
        "{invalid json",
        "INS-001",
        "LEG-01",
    ),
)


# Test 9: JSON must contain an object.

expect_pipeline_error(
    "JSON array rejected",
    lambda: _parse_proposal(
        '["PRESENT", "EV-001"]',
        "INS-001",
        "LEG-01",
    ),
)

expect_pipeline_error(
    "JSON null rejected",
    lambda: _parse_proposal(
        "null",
        "INS-001",
        "LEG-01",
    ),
)


# Test 10: Missing fields.

def missing_field_response():
    data = {
        "classification": "PRESENT",
        "evidence_references": ["EV-001"],
        "unknown_reason": None,
    }

    return _parse_proposal(
        json.dumps(data),
        "INS-001",
        "LEG-01",
    )


expect_pipeline_error(
    "Missing required field rejected",
    missing_field_response,
)

# The field exists here, but the response still has the
# required key set. Its incorrect value type is tested below.


expect_pipeline_error(
    "Unexpected field rejected",
    lambda: parse_valid_response(
        extra_field="unexpected",
    ),
)


# Test 11: Invalid classification.

expect_pipeline_error(
    "Unknown classification rejected",
    lambda: parse_valid_response(
        classification="MAYBE",
    ),
)

expect_pipeline_error(
    "Non-string classification rejected",
    lambda: parse_valid_response(
        classification=123,
    ),
)


# Test 12: Invalid unknown reason.

expect_pipeline_error(
    "Unknown reason outside enum rejected",
    lambda: parse_valid_response(
        classification="UNKNOWN",
        unknown_reason="NOT_A_VALID_REASON",
    ),
)


# Test 13: Evidence references must be a list of strings.

expect_pipeline_error(
    "Evidence references as string rejected",
    lambda: parse_valid_response(
        evidence_references="EV-001",
    ),
)

expect_pipeline_error(
    "Evidence references as non-string list rejected",
    lambda: parse_valid_response(
        evidence_references=["EV-001", 123],
    ),
)

expect_pipeline_error(
    "Evidence references as null rejected",
    lambda: parse_valid_response(
        evidence_references=None,
    ),
)


# Test 14: Reasoning summary must be a string.

expect_pipeline_error(
    "Non-string reasoning summary rejected",
    lambda: parse_valid_response(
        reasoning_summary=123,
    ),
)


print("\nModel response parsing tests passed.")


class TrackingCoreAdapter:
    """Tracks calls across the Python/C++ boundary."""

    def __init__(self, delegate):
        self.delegate = delegate
        self.validation_calls = 0
        self.evaluation_calls = 0

    def validate_inspection(self, inspection):
        self.validation_calls += 1
        return self.delegate.validate_inspection(inspection)

    def evaluate_component(self, inspection, proposal):
        self.evaluation_calls += 1
        return self.delegate.evaluate_component(
            inspection,
            proposal,
        )


# Test 15: Invalid target must stop before model invocation.

tracking_core = TrackingCoreAdapter(CppCoreAdapter())
model_adapter = MockModelAdapter(valid_response)

try:
    run_agent(
        inspection=inspection,
        component_id="LEG-99",
        target_evidence=inspection.evidence,
        adapter=model_adapter,
        core_adapter=tracking_core,
    )

    raise AssertionError(
        "Expected ContractError for unknown target."
    )

except ContractError:
    pass

assert tracking_core.validation_calls == 1
assert tracking_core.evaluation_calls == 0
assert model_adapter.call_count == 0

print("[PASS] Invalid target rejected before model invocation")



# Test 16: Malformed model response must stop before C++ evaluation.

tracking_core = TrackingCoreAdapter(CppCoreAdapter())
model_adapter = MockModelAdapter("{invalid json")

try:
    run_agent(
        inspection=inspection,
        component_id="LEG-01",
        target_evidence=inspection.evidence,
        adapter=model_adapter,
        core_adapter=tracking_core,
    )

    raise AssertionError(
        "Expected PipelineError for malformed model response."
    )

except PipelineError as exc:
    assert "not valid JSON" in str(exc)

assert tracking_core.validation_calls == 1
assert model_adapter.call_count == 1
assert tracking_core.evaluation_calls == 0

print("[PASS] Malformed model response rejected before C++ evaluation")


# Test 17: Valid JSON with semantically invalid evidence
# must reach C++, where the proposal is rejected.

tracking_core = TrackingCoreAdapter(CppCoreAdapter())

invalid_evidence_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-999"],
    "reasoning_summary": "Unsupported evidence reference.",
    "unknown_reason": null
}
"""

model_adapter = MockModelAdapter(invalid_evidence_response)

result = run_agent(
    inspection=inspection,
    component_id="LEG-01",
    target_evidence=inspection.evidence,
    adapter=model_adapter,
    core_adapter=tracking_core,
)

assert model_adapter.call_count == 1
assert tracking_core.validation_calls == 1
assert tracking_core.evaluation_calls == 1
assert result.core_result["validation"]["status"] == "INVALID"

print("[PASS] Semantically invalid proposal reaches C++ and is rejected")


# Test 18: Successful pipeline executes each boundary once.

tracking_core = TrackingCoreAdapter(CppCoreAdapter())
model_adapter = MockModelAdapter(valid_response)

result = run_agent(
    inspection=inspection,
    component_id="LEG-01",
    target_evidence=inspection.evidence,
    adapter=model_adapter,
    core_adapter=tracking_core,
)

assert tracking_core.validation_calls == 1
assert model_adapter.call_count == 1
assert tracking_core.evaluation_calls == 1
assert result.core_result["validation"]["status"] == "VALID"

print("[PASS] Successful pipeline invokes each boundary exactly once")


print("\nPipeline failure-path tests passed.")

