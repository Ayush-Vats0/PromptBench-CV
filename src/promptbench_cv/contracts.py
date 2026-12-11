from .models import (
    Inspection,
    AgentProposal,
    Classification,
    AssociationStatus,
    UnknownReason,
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

    if not isinstance(inspection.targets, list):
        raise ContractError("targets must be a list.")

    if not inspection.targets:
        raise ContractError("Inspection must contain at least one target.")

    if not isinstance(inspection.evidence, list):
        raise ContractError("evidence must be a list.")

    if not isinstance(inspection.detections, list):
        raise ContractError("detections must be a list.")

    # Validate target components.
    target_ids = set()

    for target in inspection.targets:
        _require_non_empty(target.component_id, "component_id")

        if target.component_id in target_ids:
            raise ContractError(
                f"Duplicate target component ID: {target.component_id}"
            )

        target_ids.add(target.component_id)

    # Validate evidence records.
    evidence_ids = set()

    for evidence in inspection.evidence:
        _require_non_empty(evidence.evidence_id, "evidence_id")

        if evidence.evidence_id in evidence_ids:
            raise ContractError(
                f"Duplicate evidence ID: {evidence.evidence_id}"
            )

        evidence_ids.add(evidence.evidence_id)

    # Validate detections.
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

        if not isinstance(
            detection.association_status,
            AssociationStatus,
        ):
            raise ContractError(
                f"Invalid association status on detection "
                f"{detection.detection_id}."
            )

        if not isinstance(detection.candidate_component_ids, list):
            raise ContractError(
                "candidate_component_ids must be a list."
            )

        if len(detection.candidate_component_ids) != len(
            set(detection.candidate_component_ids)
        ):
            raise ContractError(
                f"Duplicate candidate component IDs on detection "
                f"{detection.detection_id}."
            )

        for candidate_id in detection.candidate_component_ids:
            if candidate_id not in target_ids:
                raise ContractError(
                    f"Detection {detection.detection_id} references "
                    f"unknown candidate component: {candidate_id}"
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

            if detection.candidate_component_ids:
                raise ContractError(
                    "Resolved detections must not contain "
                    "candidate component IDs."
                )

        elif detection.association_status == AssociationStatus.UNRESOLVED:

            if detection.associated_component_id is not None:
                raise ContractError(
                    f"Unresolved detection {detection.detection_id} "
                    "must not identify a confirmed component."
                )

            if not detection.candidate_component_ids:
                raise ContractError(
                    "Unresolved detections must identify at least "
                    "one candidate component."
                )


def validate_agent_proposal(
    proposal: AgentProposal,
    inspection: Inspection,
) -> None:
    """Validate an agent proposal against its inspection context."""

    if not isinstance(proposal, AgentProposal):
        raise ContractError("Input must be an AgentProposal.")

    # Validate the inspection before relying on its contents.
    validate_inspection(inspection)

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

    if proposal.unknown_reason is not None and not isinstance(
        proposal.unknown_reason,
        UnknownReason,
    ):
        raise ContractError("Invalid unknown_reason.")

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

    if proposal.classification == Classification.PRESENT:
        if not proposal.evidence_references:
            raise ContractError(
                "PRESENT classification requires supporting evidence."
            )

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
                (
                    detection.association_status == AssociationStatus.RESOLVED
                    and detection.associated_component_id == proposal.component_id
                )
                or (
                    proposal.classification == Classification.UNKNOWN
                    and detection.association_status == AssociationStatus.UNRESOLVED
                    and proposal.component_id in detection.candidate_component_ids
                )
                for detection in linked_detections
            )

            if not supports_target:
                raise ContractError(
                    f"Evidence {evidence_id} is not attributable "
                    f"to target {proposal.component_id}."
                )


