from promptbench_cv.models import (
    Inspection,
    TargetComponent,
    Evidence,
    Detection,
    TargetRole,
    VisibilityStatus,
    AssociationStatus,
)
from promptbench_cv.prompt_builder import build_target_prompt
from promptbench_cv.contracts import ContractError


def make_target(component_id):
    return TargetComponent(
        component_id=component_id,
        role=TargetRole.PRIMARY,
        is_critical=True,
        visibility=VisibilityStatus.ADEQUATE,
        coverage_status=True,
        detector_capability=True,
    )


def make_evidence(evidence_id, source_reference=None):
    return Evidence(
        evidence_id=evidence_id,
        source_reference=source_reference or f"images/{evidence_id}.jpg",
        provenance="Synthetic inspection image",
    )


def make_detection(
    detection_id,
    evidence_id,
    association_status,
    associated_component_id=None,
    candidate_component_ids=None,
):
    return Detection(
        detection_id=detection_id,
        defect_type="CORROSION",
        evidence_id=evidence_id,
        associated_component_id=associated_component_id,
        association_status=association_status,
        candidate_component_ids=candidate_component_ids or [],
    )


def make_inspection(detections=None):
    evidence = make_evidence("EV-001", "images/shared-image.jpg")

    return Inspection(
        inspection_id="INS-001",
        targets=[
            make_target("LEG-01"),
            make_target("LEG-02"),
        ],
        evidence=[evidence],
        detections=detections or [],
    )


def expect_contract_error(description, operation):
    try:
        operation()
    except ContractError:
        print(f"[PASS] {description}")
        return

    raise AssertionError(
        f"Expected ContractError: {description}"
    )


# --------------------------------------------------
# Test 1: Basic valid prompt construction
# --------------------------------------------------

inspection = make_inspection([
    make_detection(
        "DET-001",
        "EV-001",
        AssociationStatus.RESOLVED,
        "LEG-01",
    )
])

prompt = build_target_prompt(
    inspection,
    "LEG-01",
    inspection.evidence,
)

assert "LEG-01" in prompt
assert "EV-001" in prompt
assert "DET-001" in prompt
assert "PRESENT" in prompt
assert "ABSENT" in prompt
assert "UNKNOWN" in prompt

print("[PASS] Basic prompt construction")


# --------------------------------------------------
# Test 2: Unknown target must be rejected
# --------------------------------------------------

expect_contract_error(
    "Unknown target rejected",
    lambda: build_target_prompt(
        inspection,
        "LEG-99",
        inspection.evidence,
    ),
)


# --------------------------------------------------
# Test 3: target_evidence must be a list
# --------------------------------------------------

expect_contract_error(
    "Non-list target evidence rejected",
    lambda: build_target_prompt(
        inspection,
        "LEG-01",
        inspection.evidence[0],
    ),
)


# --------------------------------------------------
# Test 4: Evidence entries must be Evidence records
# --------------------------------------------------

expect_contract_error(
    "Non-Evidence record rejected",
    lambda: build_target_prompt(
        inspection,
        "LEG-01",
        ["EV-001"],
    ),
)


# --------------------------------------------------
# Test 5: Duplicate evidence IDs must be rejected
# --------------------------------------------------

duplicate_evidence = make_evidence(
    "EV-001",
    "images/duplicate.jpg",
)

expect_contract_error(
    "Duplicate evidence rejected",
    lambda: build_target_prompt(
        inspection,
        "LEG-01",
        [inspection.evidence[0], duplicate_evidence],
    ),
)


# --------------------------------------------------
# Test 6: Evidence must belong to this inspection
# --------------------------------------------------

foreign_evidence = make_evidence(
    "EV-999",
    "images/external.jpg",
)

expect_contract_error(
    "Evidence from another inspection rejected",
    lambda: build_target_prompt(
        inspection,
        "LEG-01",
        [foreign_evidence],
    ),
)


# --------------------------------------------------
# Test 7: Unresolved association cannot support target
# --------------------------------------------------

unresolved_inspection = make_inspection([
    make_detection(
        "DET-UNRESOLVED",
        "EV-001",
        AssociationStatus.UNRESOLVED,
        None,
        ["LEG-01", "LEG-02"],
    )
])

expect_contract_error(
    "Unresolved-only evidence rejected",
    lambda: build_target_prompt(
        unresolved_inspection,
        "LEG-01",
        unresolved_inspection.evidence,
    ),
)


# --------------------------------------------------
# Test 8: Evidence resolved only to another target
# --------------------------------------------------

other_target_inspection = make_inspection([
    make_detection(
        "DET-LEG-02",
        "EV-001",
        AssociationStatus.RESOLVED,
        "LEG-02",
    )
])

expect_contract_error(
    "Evidence associated only with another target rejected",
    lambda: build_target_prompt(
        other_target_inspection,
        "LEG-01",
        other_target_inspection.evidence,
    ),
)


# --------------------------------------------------
# Test 9: Shared evidence must not leak detections
# --------------------------------------------------

shared_evidence_inspection = make_inspection([
    make_detection(
        "DET-LEG-01",
        "EV-001",
        AssociationStatus.RESOLVED,
        "LEG-01",
    ),
    make_detection(
        "DET-LEG-02",
        "EV-001",
        AssociationStatus.RESOLVED,
        "LEG-02",
    ),
    make_detection(
        "DET-UNRESOLVED",
        "EV-001",
        AssociationStatus.UNRESOLVED,
        None,
        ["LEG-01", "LEG-02"],
    ),
])

leg_01_prompt = build_target_prompt(
    shared_evidence_inspection,
    "LEG-01",
    shared_evidence_inspection.evidence,
)

assert "DET-LEG-01" in leg_01_prompt
assert "DET-LEG-02" not in leg_01_prompt
assert "DET-UNRESOLVED" not in leg_01_prompt

print(
    "[PASS] Shared evidence: only LEG-01 resolved "
    "detection appears in LEG-01 prompt"
)


# --------------------------------------------------
# Test 10: Reverse target isolation
# --------------------------------------------------

leg_02_prompt = build_target_prompt(
    shared_evidence_inspection,
    "LEG-02",
    shared_evidence_inspection.evidence,
)

assert "DET-LEG-02" in leg_02_prompt
assert "DET-LEG-01" not in leg_02_prompt
assert "DET-UNRESOLVED" not in leg_02_prompt

print(
    "[PASS] Shared evidence: only LEG-02 resolved "
    "detection appears in LEG-02 prompt"
)


# --------------------------------------------------
# Test 11: Evidence with no linked detections
# --------------------------------------------------

unlinked_evidence_inspection = make_inspection([])

unlinked_prompt = build_target_prompt(
    unlinked_evidence_inspection,
    "LEG-01",
    unlinked_evidence_inspection.evidence,
)

assert "EV-001" in unlinked_prompt
assert "No resolved detections supplied for this target." in unlinked_prompt

print("[PASS] Evidence without linked detections remains usable")


print("\nAll prompt builder tests passed.")

