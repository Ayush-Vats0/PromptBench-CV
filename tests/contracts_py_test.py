from promptbench_cv.models import (
    Inspection,
    TargetComponent,
    Evidence,
    Detection,
    AgentProposal,
    TargetRole,
    VisibilityStatus,
    AssociationStatus,
    Classification,
    UnknownReason,
)

from promptbench_cv.contracts import (
    ContractError,
    validate_inspection,
    validate_agent_proposal,
)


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
        ),
        TargetComponent(
            component_id="LEG-02",
            role=TargetRole.SUPPLEMENTARY,
            is_critical=False,
            visibility=VisibilityStatus.ADEQUATE,
            coverage_status=True,
            detector_capability=True,
        ),
    ],
    evidence=[
        Evidence(
            evidence_id="EV-001",
            source_reference="fixture_001",
            provenance="Synthetic test fixture",
        )
    ],
    detections=[
        Detection(
            detection_id="DET-001",
            defect_type="CORROSION",
            evidence_id="EV-001",
            associated_component_id="LEG-01",
            association_status=AssociationStatus.RESOLVED,
        )
    ],
)

proposal = AgentProposal(
    inspection_id="INS-001",
    component_id="LEG-01",
    classification=Classification.PRESENT,
    evidence_references=["EV-001"],
    reasoning_summary="Visible corrosion is supported by the evidence.",
    unknown_reason=None,
)

validate_inspection(inspection)
validate_agent_proposal(proposal, inspection)

print("Inspection validation: PASSED")
print("Proposal validation: PASSED")

