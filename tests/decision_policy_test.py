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
    InspectionStatus,
)

from promptbench_cv.decision_policy import (
    evaluate_component,
    evaluate_inspection,
)


def make_target(
    component_id,
    role=TargetRole.PRIMARY,
    critical=False,
    visibility=VisibilityStatus.ADEQUATE,
    coverage=True,
    capability=True,
):
    return TargetComponent(
        component_id=component_id,
        role=role,
        is_critical=critical,
        visibility=visibility,
        coverage_status=coverage,
        detector_capability=capability,
    )


def make_evidence(evidence_id):
    return Evidence(
        evidence_id=evidence_id,
        source_reference=f"fixture_{evidence_id}",
        provenance="Synthetic test fixture",
    )


def make_proposal(
    component_id,
    classification,
    evidence_references=None,
    unknown_reason=None,
):
    return AgentProposal(
        inspection_id="INS-TEST",
        component_id=component_id,
        classification=classification,
        evidence_references=evidence_references or [],
        reasoning_summary="Test proposal",
        unknown_reason=unknown_reason,
    )


# --------------------------------------------------
# Component-level decision tests
# --------------------------------------------------

def test_positive_detection_overrides_absent():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01")],
        evidence=[make_evidence("EV-01")],
        detections=[
            Detection(
                detection_id="DET-01",
                defect_type="CORROSION",
                evidence_id="EV-01",
                associated_component_id="LEG-01",
                association_status=AssociationStatus.RESOLVED,
                candidate_component_ids=[],
            )
        ],
    )

    proposal = make_proposal(
        "LEG-01",
        Classification.ABSENT,
        ["EV-01"],
    )

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.PRESENT
    assert result.supporting_evidence_ids == ["EV-01"]


def test_absent_with_adequate_conditions():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01")],
        evidence=[make_evidence("EV-01")],
        detections=[],
    )

    proposal = make_proposal(
        "LEG-01",
        Classification.ABSENT,
        ["EV-01"],
    )

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.ABSENT
    assert result.unknown_reason is None


def test_inadequate_visibility_returns_unknown():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[
            make_target(
                "LEG-01",
                visibility=VisibilityStatus.INADEQUATE,
            )
        ],
        evidence=[make_evidence("EV-01")],
        detections=[],
    )

    proposal = make_proposal("LEG-01", Classification.ABSENT)

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.UNKNOWN
    assert result.unknown_reason == UnknownReason.INSUFFICIENT_VISIBILITY


def test_unverified_coverage_returns_unknown():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01", coverage=None)],
        evidence=[make_evidence("EV-01")],
        detections=[],
    )

    proposal = make_proposal("LEG-01", Classification.ABSENT)

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.UNKNOWN
    assert result.unknown_reason == UnknownReason.INSUFFICIENT_COVERAGE


def test_unverified_capability_returns_unknown():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01", capability=None)],
        evidence=[make_evidence("EV-01")],
        detections=[],
    )

    proposal = make_proposal("LEG-01", Classification.ABSENT)

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.UNKNOWN
    assert result.unknown_reason == UnknownReason.CAPABILITY_UNVERIFIED


def test_unresolved_association_returns_unknown():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01")],
        evidence=[make_evidence("EV-01")],
        detections=[
            Detection(
                detection_id="DET-01",
                defect_type="CORROSION",
                evidence_id="EV-01",
                associated_component_id=None,
                association_status=AssociationStatus.UNRESOLVED,
                candidate_component_ids=["LEG-01"],
            )
        ],
    )

    proposal = make_proposal(
        "LEG-01",
        Classification.UNKNOWN,
        ["EV-01"],
        UnknownReason.ASSOCIATION_UNRESOLVED,
    )

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.UNKNOWN
    assert result.unknown_reason == UnknownReason.ASSOCIATION_UNRESOLVED


def test_present_without_confirmed_detection_returns_unknown():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[make_target("LEG-01")],
        evidence=[make_evidence("EV-01")],
        detections=[],
    )

    proposal = make_proposal(
        "LEG-01",
        Classification.PRESENT,
        ["EV-01"],
    )

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.UNKNOWN
    assert result.unknown_reason == UnknownReason.INSUFFICIENT_EVIDENCE


def test_nearby_component_detection_does_not_contaminate_target():
    inspection = Inspection(
        inspection_id="INS-TEST",
        targets=[
            make_target("LEG-01"),
            make_target("LEG-02", role=TargetRole.SUPPLEMENTARY),
        ],
        evidence=[make_evidence("EV-01")],
        detections=[
            Detection(
                detection_id="DET-01",
                defect_type="CORROSION",
                evidence_id="EV-01",
                associated_component_id="LEG-01",
                association_status=AssociationStatus.RESOLVED,
                candidate_component_ids=[],
            )
        ],
    )

    proposal = make_proposal("LEG-02", Classification.ABSENT)

    result = evaluate_component(inspection, proposal)

    assert result.classification == Classification.ABSENT


# --------------------------------------------------
# Inspection-level aggregation tests
# --------------------------------------------------

def make_aggregate_inspection(unresolved_candidates=None):
    targets = []

    for index in range(1, 11):
        if index <= 4:
            targets.append(
                make_target(
                    f"PRIMARY-{index}",
                    role=TargetRole.PRIMARY,
                    critical=(index == 1),
                )
            )
        else:
            targets.append(
                make_target(
                    f"SUPPLEMENTARY-{index}",
                    role=TargetRole.SUPPLEMENTARY,
                )
            )

    evidence = []
    detections = []

    for index, candidate_id in enumerate(
        unresolved_candidates or [],
        start=1,
    ):
        evidence_id = f"EV-{index:02d}"
        evidence.append(make_evidence(evidence_id))

        detections.append(
            Detection(
                detection_id=f"DET-{index:02d}",
                defect_type="CORROSION",
                evidence_id=evidence_id,
                associated_component_id=None,
                association_status=AssociationStatus.UNRESOLVED,
                candidate_component_ids=[candidate_id],
            )
        )

    return Inspection(
        inspection_id="INS-TEST",
        targets=targets,
        evidence=evidence,
        detections=detections,
    )


def test_no_unresolved_associations_is_accepted():
    inspection = make_aggregate_inspection()

    result = evaluate_inspection(inspection)

    assert result.status == InspectionStatus.ACCEPTED
    assert result.unresolved_association_count == 0


def test_two_supplementary_unresolved_are_accepted_with_exceptions():
    inspection = make_aggregate_inspection(
        ["SUPPLEMENTARY-5", "SUPPLEMENTARY-6"]
    )

    result = evaluate_inspection(inspection)

    assert result.status == InspectionStatus.ACCEPTED_WITH_EXCEPTIONS
    assert result.unresolved_association_count == 2


def test_three_unresolved_exceed_overall_limit():
    inspection = make_aggregate_inspection(
        [
            "SUPPLEMENTARY-5",
            "SUPPLEMENTARY-6",
            "SUPPLEMENTARY-7",
        ]
    )

    result = evaluate_inspection(inspection)

    assert result.status == InspectionStatus.REVIEW_REQUIRED
    assert result.unresolved_association_count == 3


def test_primary_unresolved_exceeds_primary_limit():
    inspection = make_aggregate_inspection(
        ["PRIMARY-2"]
    )

    result = evaluate_inspection(inspection)

    assert result.status == InspectionStatus.REVIEW_REQUIRED


def test_critical_primary_unresolved_requires_review():
    inspection = make_aggregate_inspection(
        ["PRIMARY-1"]
    )

    result = evaluate_inspection(inspection)

    assert result.status == InspectionStatus.REVIEW_REQUIRED


def test_duplicate_unresolved_detections_count_target_once():
    inspection = make_aggregate_inspection(
        [
            "SUPPLEMENTARY-5",
            "SUPPLEMENTARY-5",
        ]
    )

    result = evaluate_inspection(inspection)

    assert result.unresolved_association_count == 1
    assert result.status == InspectionStatus.ACCEPTED_WITH_EXCEPTIONS

def test_one_unresolved_out_of_two_targets_requires_review():
    inspection = Inspection(
        inspection_id="INS-SMALL",
        targets=[
            make_target("PRIMARY-1", critical=True),
            make_target(
                "SUPPLEMENTARY-1",
                role=TargetRole.SUPPLEMENTARY,
            ),
        ],
        evidence=[make_evidence("EV-01")],
        detections=[
            Detection(
                detection_id="DET-01",
                defect_type="CORROSION",
                evidence_id="EV-01",
                associated_component_id=None,
                association_status=AssociationStatus.UNRESOLVED,
                candidate_component_ids=["SUPPLEMENTARY-1"],
            )
        ],
    )

    result = evaluate_inspection(inspection)

    assert result.unresolved_association_count == 1
    assert result.status == InspectionStatus.REVIEW_REQUIRED


# --------------------------------------------------
# Execute tests
# --------------------------------------------------

component_tests = [
    test_positive_detection_overrides_absent,
    test_absent_with_adequate_conditions,
    test_inadequate_visibility_returns_unknown,
    test_unverified_coverage_returns_unknown,
    test_unverified_capability_returns_unknown,
    test_unresolved_association_returns_unknown,
    test_present_without_confirmed_detection_returns_unknown,
    test_nearby_component_detection_does_not_contaminate_target,
]

aggregate_tests = [
    test_no_unresolved_associations_is_accepted,
    test_two_supplementary_unresolved_are_accepted_with_exceptions,
    test_three_unresolved_exceed_overall_limit,
    test_primary_unresolved_exceeds_primary_limit,
    test_critical_primary_unresolved_requires_review,
    test_duplicate_unresolved_detections_count_target_once,
]

aggregate_tests.append(
    test_one_unresolved_out_of_two_targets_requires_review
)

for test in component_tests + aggregate_tests:
    test()
    print(f"{test.__name__}: PASSED")

print("All decision policy tests: PASSED")

