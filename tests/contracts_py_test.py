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
        ),
        Evidence(
            evidence_id="EV-002",
            source_reference="fixture_002",
            provenance="Synthetic test fixture",
        ),
    ],
    detections=[
        Detection(
            detection_id="DET-001",
            defect_type="CORROSION",
            evidence_id="EV-001",
            associated_component_id="LEG-01",
            association_status=AssociationStatus.RESOLVED,
            candidate_component_ids=[],
    ),
    Detection(
        detection_id="DET-002",
            defect_type="CORROSION",
            evidence_id="EV-002",
            associated_component_id=None,
            association_status=AssociationStatus.UNRESOLVED,
            candidate_component_ids=["LEG-01", "LEG-02"],
        ),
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


from copy import deepcopy


def expect_rejection(test_name, test_inspection, test_proposal=None):
    try:
        if test_proposal is None:
            validate_inspection(test_inspection)
        else:
            validate_agent_proposal(test_proposal, test_inspection)

    except ContractError:
        print(f"{test_name}: PASSED (invalid input rejected)")
        return

    raise AssertionError(
        f"{test_name}: FAILED (invalid input was accepted)"
    )


# Test 1: An unresolved detection must have candidate components.
bad_inspection = deepcopy(inspection)
bad_inspection.detections[1].candidate_component_ids = []

expect_rejection(
    "Unresolved detection without candidates",
    bad_inspection,
)


# Test 2: Candidate component IDs must exist in the inspection.
bad_inspection = deepcopy(inspection)
bad_inspection.detections[1].candidate_component_ids = ["LEG-99"]

expect_rejection(
    "Unknown candidate component",
    bad_inspection,
)


# Test 3: A resolved detection cannot contain candidate IDs.
bad_inspection = deepcopy(inspection)
bad_inspection.detections[0].candidate_component_ids = ["LEG-02"]

expect_rejection(
    "Resolved detection with candidate IDs",
    bad_inspection,
)


# Test 4: PRESENT requires supporting evidence.
bad_proposal = deepcopy(proposal)
bad_proposal.evidence_references = []

expect_rejection(
    "PRESENT without evidence",
    inspection,
    bad_proposal,
)


# Test 5: An invalid UNKNOWN reason must be rejected.
bad_proposal = deepcopy(proposal)
bad_proposal.classification = Classification.UNKNOWN
bad_proposal.unknown_reason = "INVALID_REASON"

expect_rejection(
    "UNKNOWN with invalid reason",
    inspection,
    bad_proposal,
)

