from .models import AssociationStatus, Inspection


def find_ineligible_evidence_id(
    inspection: Inspection,
    component_id: str,
    evidence_ids: list[str],
) -> str | None:
    """
    Return the first evidence ID that cannot be used in a
    target-specific prompt, or None when all evidence is eligible.

    Evidence with no linked detections is eligible.

    Evidence with linked detections is eligible only when at
    least one linked detection has a RESOLVED association
    with the requested target.
    """

    for evidence_id in evidence_ids:
        linked_detections = [
            detection
            for detection in inspection.detections
            if detection.evidence_id == evidence_id
        ]

        if not linked_detections:
            continue

        supports_target = any(
            detection.association_status == AssociationStatus.RESOLVED
            and detection.associated_component_id == component_id
            for detection in linked_detections
        )

        if not supports_target:
            return evidence_id

    return None

