from .models import (
    Inspection,
    AgentProposal,
    Classification,
    AssociationStatus,
)


class ContractError(Exception):
    """Raised when an inspection or agent proposal violates its contract."""


def _require_non_empty(value: str, field_name: str) -> None:
    if not isinstance(value, str) or not value.strip():
        raise ContractError(f"{field_name} must be a non-empty string.")


def validate_inspection(inspection: Inspection) -> None:
    """Validate the internal consistency of an inspection."""

    if not isinstance(inspection, Inspection):
        raise ContractError("Input must be an Inspection.")

    _require_non_empty(inspection.inspection_id, "inspection_id")

    if not inspection.targets:
        raise ContractError("Inspection must contain at least one target.")

    target_ids = set()

    for target in inspection.targets:
        _require_non_empty(target.component_id, "component_id")

        if target.component_id in target_ids:
            raise ContractError(
                f"Duplicate component ID: {target.component_id}"
            )

        target_ids.add(target.component_id)

    evidence_ids = set()

    for evidence in inspection.evidence:
        _require_non_empty(evidence.evidence_id, "evidence_id")

        if evidence.evidence_id in evidence_ids:
            raise ContractError(
                f"Duplicate evidence ID: {evidence.evidence_id}"
            )

        evidence_ids.add(evidence.evidence_id)

    detection_ids = set()

    for detection in inspection.detections:
        _require_non_empty(detection.detection_id, "detection_id")

        if detection.detection_id in detection_ids:
            raise ContractError(
                f"Duplicate detection ID: {detection.detection_id}"
            )

        detection_ids.add(detection.detection_id)

        if detection.evidence_id not in evidence_ids:
            raise ContractError(
                f"Detection {detection.detection_id} references "
                f"unknown evidence: {detection.evidence_id}"
            )

        if detection.association_status == AssociationStatus.RESOLVED:
            if detection.associated_component_id is None:
                raise ContractError(
                    f"Resolved detection {detection.detection_id} "
                    "must identify a component."
                )

            if detection.associated_component_id not in target_ids:
                raise ContractError(
                    f"Detection {detection.detection_id} references "
                    f"unknown component: "
                    f"{detection.associated_component_id}"
                )

        elif detection.association_status == AssociationStatus.UNRESOLVED:
            if detection.associated_component_id is not None:
                raise ContractError(
                    f"Unresolved detection {detection.detection_id} "
                    "must not identify a component."
                )
        else:
            raise ContractError(
                f"Invalid association status on detection "
                f"{detection.detection_id}."
            )


def validate_agent_proposal(
    proposal: AgentProposal,
    inspection: Inspection,
) -> None:
    """Validate an agent proposal against its inspection context."""

    if not isinstance(proposal, AgentProposal):
        raise ContractError("Input must be an AgentProposal.")

    _require_non_empty(proposal.inspection_id, "inspection_id")
    _require_non_empty(proposal.component_id, "component_id")

    if proposal.inspection_id != inspection.inspection_id:
        raise ContractError(
            "Proposal inspection ID does not match the supplied inspection."
        )

    target_ids = {
        target.component_id for target in inspection.targets
    }

    if proposal.component_id not in target_ids:
        raise ContractError(
            f"Proposal references unknown component: "
            f"{proposal.component_id}"
        )

    if not isinstance(proposal.classification, Classification):
        raise ContractError("Proposal contains an invalid classification.")

    if proposal.classification == Classification.UNKNOWN:
        if proposal.unknown_reason is None:
            raise ContractError(
                "UNKNOWN classification requires an unknown_reason."
            )
    elif proposal.unknown_reason is not None:
        raise ContractError(
            "Only UNKNOWN classification may contain an unknown_reason."
        )

    if not isinstance(proposal.evidence_references, list):
        raise ContractError("evidence_references must be a list.")

    if not isinstance(proposal.reasoning_summary, str):
        raise ContractError("reasoning_summary must be a string.")

    evidence_ids = {
        evidence.evidence_id for evidence in inspection.evidence
    }

    for evidence_id in proposal.evidence_references:
        if evidence_id not in evidence_ids:
            raise ContractError(
                f"Proposal references unknown evidence: {evidence_id}"
            )

        linked_detections = [
            detection
            for detection in inspection.detections
            if detection.evidence_id == evidence_id
        ]

        # If detections exist for this evidence, at least one must
        # be explicitly and successfully associated with this target.
        if linked_detections:
            supports_target = any(
                detection.association_status == AssociationStatus.RESOLVED
                and detection.associated_component_id == proposal.component_id
                for detection in linked_detections
            )

            if not supports_target:
                raise ContractError(
                    f"Evidence {evidence_id} has no resolved detection "
                    f"associated with target {proposal.component_id}."
                )

