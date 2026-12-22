from .evidence_eligibility import find_ineligible_evidence_id
from .prompt_templates import PromptVersion, get_prompt_instructions
from .models import (
    Inspection,
    Evidence,
    Classification,
    AssociationStatus,
)
from .contracts import ContractError


def build_target_prompt(
    inspection: Inspection,
    component_id: str,
    target_evidence: list[Evidence],
    prompt_version: PromptVersion = PromptVersion.B1,
) -> str:
    """Build a classification prompt using target-scoped evidence."""

    target = next(
        (
            item
            for item in inspection.targets
            if item.component_id == component_id
        ),
        None,
    )

    if target is None:
        raise ContractError(
            f"Unknown target component: {component_id}"
        )

    if not isinstance(target_evidence, list):
        raise ContractError("target_evidence must be a list.")

    inspection_evidence = {
        item.evidence_id: item
        for item in inspection.evidence
    }

    selected_ids = set()

    for evidence in target_evidence:
        if not isinstance(evidence, Evidence):
            raise ContractError(
                "Every target evidence item must be an Evidence record."
            )

        if evidence.evidence_id in selected_ids:
            raise ContractError(
                f"Duplicate target evidence: {evidence.evidence_id}"
            )

        selected_ids.add(evidence.evidence_id)

        if evidence.evidence_id not in inspection_evidence:
            raise ContractError(
                f"Evidence does not belong to inspection: "
                f"{evidence.evidence_id}"
            )

    evidence_lines = []

    ineligible_evidence_id = find_ineligible_evidence_id(
        inspection=inspection,
        component_id=component_id,
        evidence_ids=[
            evidence.evidence_id
            for evidence in target_evidence
        ],
    )

    if ineligible_evidence_id is not None:
        raise ContractError(
            f"Evidence {ineligible_evidence_id} has no resolved "
            f"association with target {component_id}."
        )

    for evidence in target_evidence:
        evidence_lines.append(
            f"- Evidence ID: {evidence.evidence_id}\n"
            f"  Source reference: {evidence.source_reference}\n"
            f"  Provenance: {evidence.provenance}"
        )

    if not evidence_lines:
        evidence_section = "No target-scoped evidence supplied."
    else:
        evidence_section = "\n".join(evidence_lines)

    detection_lines = []

    for detection in inspection.detections:
        if (
            detection.evidence_id in selected_ids
            and detection.association_status == AssociationStatus.RESOLVED
            and detection.associated_component_id == component_id
        ):
            detection_lines.append(
                f"- Detection ID: {detection.detection_id}\n"
                f"  Defect type: {detection.defect_type}\n"
                f"  Evidence ID: {detection.evidence_id}"
            )

    if not detection_lines:
        detection_section = "No resolved detections supplied for this target."
    else:
        detection_section = "\n".join(detection_lines)

    instructions = get_prompt_instructions(prompt_version)

    prompt = f"""
You are classifying visible corrosion evidence for one tower-inspection
component.

INSPECTION CONTEXT
Inspection ID: {inspection.inspection_id}

TARGET COMPONENT
Component ID: {target.component_id}
Role: {target.role.value}
Critical: {target.is_critical}
Visibility: {target.visibility.value}
Coverage status: {target.coverage_status}
Detector capability: {target.detector_capability}

TARGET-SCOPED EVIDENCE
{evidence_section}

RESOLVED DETECTIONS
{detection_section}

{instructions}
""".strip()

    return prompt

