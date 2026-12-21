import json
import copy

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

from promptbench_cv.cpp_core_adapter import CppCoreAdapter


inspection = Inspection(
    inspection_id="INSP-001",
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
            visibility=VisibilityStatus.INADEQUATE,
            coverage_status=False,
            detector_capability=True,
        ),
    ],
    evidence=[
        Evidence(
            evidence_id="EV-001",
            source_reference="image-001.jpg",
            provenance="synthetic-fixture",
        ),
        Evidence(
            evidence_id="EV-002",
            source_reference="image-002.jpg",
            provenance="synthetic-fixture",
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
    inspection_id="INSP-001",
    component_id="LEG-01",
    classification=Classification.PRESENT,
    evidence_references=["EV-001"],
    reasoning_summary="Visible corrosion evidence identified.",
    unknown_reason=None,
)


adapter = CppCoreAdapter()


# Test 1: Inspection serialization.
inspection_data = json.loads(
    adapter.serialize_inspection(inspection)
)

assert inspection_data["inspection"]["inspection_id"] == "INSP-001"
assert len(inspection_data["targets"]) == 2
assert len(inspection_data["evidence"]) == 2
assert len(inspection_data["detections"]) == 2

assert (
    inspection_data["detections"][1]["associated_component_id"] is None
)

print("[PASS] Inspection serialization")


# Test 2: Proposal serialization.
proposal_data = json.loads(
    adapter.serialize_proposal(proposal)
)

assert proposal_data["classification"] == "PRESENT"
assert proposal_data["unknown_reason"] is None
assert proposal_data["evidence_references"] == ["EV-001"]

print("[PASS] Proposal serialization")


# Test 3: Actual C++ component evaluation.
component_result = adapter.evaluate_component(
    inspection,
    proposal,
)

assert component_result["validation"]["status"] == "VALID"

assert (
    component_result["component_classification"]["classification"]
    == "UNKNOWN"
)

assert (
    component_result["component_classification"]["unknown_reason"]
    == "ASSOCIATION_UNRESOLVED"
)

print("[PASS] Python-to-C++ component evaluation")


# Test 4: Actual C++ inspection evaluation.
inspection_result = adapter.evaluate_inspection(inspection)

decision = inspection_result["inspection_decision"]

assert decision["inspection_id"] == "INSP-001"
assert decision["status"] == "REVIEW_REQUIRED"
assert decision["unresolved_association_count"] == 2

print("[PASS] Python-to-C++ inspection evaluation")

print("\nAll C++ adapter tests passed.")

# Test 5: Actual C++ inspection-integrity validation.
inspection_result = adapter.validate_inspection(inspection)

assert inspection_result["status"] == "VALID"
assert inspection_result["issues"] == []

print("[PASS] Python-to-C++ inspection validation")

print("\nAll C++ adapter tests passed.")

# Test 6: Invalid inspection is rejected.
invalid_inspection = copy.deepcopy(inspection)
invalid_inspection.inspection_id = "   "

invalid_result = adapter.validate_inspection(invalid_inspection)

assert invalid_result["status"] == "INVALID"

assert any(
    issue["code"] == "EMPTY_INSPECTION_ID"
    for issue in invalid_result["issues"]
)

print("[PASS] Invalid inspection rejected by C++ validator")


# Test 7: Optional target fields preserve None as JSON null.

optional_inspection = copy.deepcopy(inspection)
optional_inspection.targets[0].coverage_status = None
optional_inspection.targets[0].detector_capability = None

optional_data = json.loads(
    adapter.serialize_inspection(optional_inspection)
)

assert optional_data["targets"][0]["coverage_status"] is None
assert optional_data["targets"][0]["detector_capability"] is None

print("[PASS] Optional target fields preserve JSON null")


# Test 8: Detection association preserves None as JSON null.

optional_detection_data = json.loads(
    adapter.serialize_inspection(inspection)
)

unresolved_detection = optional_detection_data["detections"][1]

assert unresolved_detection["associated_component_id"] is None
assert unresolved_detection["association_status"] == "UNRESOLVED"
assert unresolved_detection["candidate_component_ids"] == [
    "LEG-01",
    "LEG-02",
]

print("[PASS] Detection association serialization preserves null and candidates")


# Test 9: UNKNOWN proposal serializes its reason correctly.

unknown_proposal = AgentProposal(
    inspection_id="INSP-001",
    component_id="LEG-01",
    classification=Classification.UNKNOWN,
    evidence_references=[],
    reasoning_summary="Evidence is insufficient.",
    unknown_reason=UnknownReason.INSUFFICIENT_EVIDENCE,
)

unknown_data = json.loads(
    adapter.serialize_proposal(unknown_proposal)
)

assert unknown_data["classification"] == "UNKNOWN"
assert unknown_data["unknown_reason"] == "INSUFFICIENT_EVIDENCE"
assert unknown_data["evidence_references"] == []

print("[PASS] UNKNOWN proposal serialization")


# Test 10: Wrong domain object types are rejected.

try:
    adapter.serialize_inspection("not an inspection")
    raise AssertionError("Expected TypeError for invalid inspection.")

except TypeError:
    print("[PASS] Invalid inspection object rejected by adapter")


try:
    adapter.serialize_proposal("not a proposal")
    raise AssertionError("Expected TypeError for invalid proposal.")

except TypeError:
    print("[PASS] Invalid proposal object rejected by adapter")


# Test 11: Adapter returns decoded dictionaries.

validation_result = adapter.validate_inspection(inspection)
component_result = adapter.evaluate_component(inspection, proposal)
inspection_result = adapter.evaluate_inspection(inspection)

assert isinstance(validation_result, dict)
assert isinstance(component_result, dict)
assert isinstance(inspection_result, dict)

assert validation_result["status"] in {"VALID", "INVALID"}
assert "validation" in component_result
assert "inspection_decision" in inspection_result

print("[PASS] C++ responses decoded into Python dictionaries")


# Test 12: Invalid inspection result is preserved.

invalid_inspection = copy.deepcopy(inspection)
invalid_inspection.inspection_id = "   "

invalid_result = adapter.validate_inspection(invalid_inspection)

assert invalid_result["status"] == "INVALID"
assert any(
    issue["code"] == "EMPTY_INSPECTION_ID"
    for issue in invalid_result["issues"]
)

print("[PASS] Adapter preserves C++ validation failure details")


print("\nAdapter boundary tests passed.")

