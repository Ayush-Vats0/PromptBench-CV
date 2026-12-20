import json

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
    inspection_data["detections"][1]["associated_component_id"] == ""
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

