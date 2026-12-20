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
from promptbench_cv.pipeline import run_agent, AgentRunResult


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


def run_test(response):
    model_adapter = MockModelAdapter(response)

    return run_agent(
        inspection=inspection,
        component_id="LEG-01",
        target_evidence=inspection.evidence,
        adapter=model_adapter,
        core_adapter=core_adapter,
    )


# Test 1: Valid proposal reaches the C++ core and is evaluated.

valid_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-001"],
    "reasoning_summary": "Visible corrosion is supported by the supplied evidence.",
    "unknown_reason": null
}
"""

result = run_test(valid_response)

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

result = run_test(invalid_response)

assert isinstance(result, AgentRunResult)
assert result.proposal.evidence_references == ["EV-999"]

assert result.core_result["validation"]["status"] == "INVALID"
assert "classification" not in result.core_result

print("[PASS] Invalid proposal rejected by C++ core")


print("\nPipeline integration tests passed.")

