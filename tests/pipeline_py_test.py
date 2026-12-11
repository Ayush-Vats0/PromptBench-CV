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
from promptbench_cv.pipeline import run_agent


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


mock_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-001"],
    "reasoning_summary": "Visible corrosion is supported by the supplied evidence.",
    "unknown_reason": null
}
"""

adapter = MockModelAdapter(mock_response)

proposal = run_agent(
    inspection=inspection,
    component_id="LEG-01",
    target_evidence=inspection.evidence,
    adapter=adapter,
)

assert isinstance(proposal.classification, Classification)
assert proposal.classification == Classification.PRESENT
assert proposal.component_id == "LEG-01"
assert proposal.evidence_references == ["EV-001"]

print("Agent pipeline: PASSED")
print("Classification:", proposal.classification.value)
print("Target:", proposal.component_id)
print("Evidence:", proposal.evidence_references)

