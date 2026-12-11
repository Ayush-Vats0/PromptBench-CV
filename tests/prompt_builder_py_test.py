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

prompt = build_target_prompt(
    inspection,
    "LEG-01",
    inspection.evidence,
)

assert "LEG-01" in prompt
assert "EV-001" in prompt
assert "PRESENT" in prompt
assert "ABSENT" in prompt
assert "UNKNOWN" in prompt

print("Prompt construction: PASSED")
print(prompt)

