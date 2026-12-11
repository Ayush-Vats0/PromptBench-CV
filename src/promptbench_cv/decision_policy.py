from math import floor

from .models import (
    Inspection,
    AgentProposal,
    Classification,
    AssociationStatus,
    VisibilityStatus,
    UnknownReason,
    ComponentClassification,
    TargetRole,
    InspectionStatus,
    InspectionDecision,
)

from .contracts import (
    validate_inspection,
    validate_agent_proposal,
)

def _unknown_result(
    inspection: Inspection,
    component_id: str,
    reason: UnknownReason,
    evidence_ids: list[str] | None = None,
) -> ComponentClassification:
    """Construct an UNKNOWN component classification."""

    return ComponentClassification(
        inspection_id=inspection.inspection_id,
        component_id=component_id,
        classification=Classification.UNKNOWN,
        unknown_reason=reason,
        supporting_evidence_ids=evidence_ids or [],
    )


def evaluate_component(
    inspection: Inspection,
    proposal: AgentProposal,
) -> ComponentClassification:
    """
    Evaluate an agent proposal against authoritative inspection data.

    The resulting classification is determined by the decision policy,
    not accepted blindly from the agent.
    """

    validate_inspection(inspection)
    validate_agent_proposal(proposal, inspection)

    component_id = proposal.component_id

    target = next(
        target
        for target in inspection.targets
        if target.component_id == component_id
    )

    # Step 1: Check for unresolved corrosion associations
    # that could belong to this target.

    unresolved_evidence_ids = [
        detection.evidence_id
        for detection in inspection.detections
        if (
            detection.defect_type.upper() == "CORROSION"
            and detection.association_status == AssociationStatus.UNRESOLVED
            and component_id in detection.candidate_component_ids
        )
    ]

    if unresolved_evidence_ids:
        return _unknown_result(
            inspection,
            component_id,
            UnknownReason.ASSOCIATION_UNRESOLVED,
            list(dict.fromkeys(unresolved_evidence_ids)),
        )

    # Step 2: Visibility must be adequate.

    if target.visibility != VisibilityStatus.ADEQUATE:
        return _unknown_result(
            inspection,
            component_id,
            UnknownReason.INSUFFICIENT_VISIBILITY,
        )

    # Step 3: Find confirmed corrosion detections
    # explicitly associated with this target.

    confirmed_corrosion_evidence_ids = [
        detection.evidence_id
        for detection in inspection.detections
        if (
            detection.defect_type.upper() == "CORROSION"
            and detection.association_status == AssociationStatus.RESOLVED
            and detection.associated_component_id == component_id
        )
    ]

    confirmed_corrosion_evidence_ids = list(
        dict.fromkeys(confirmed_corrosion_evidence_ids)
    )

    # Step 4: Positive target-specific evidence overrides
    # a contradictory agent proposal.

    if confirmed_corrosion_evidence_ids:
        return ComponentClassification(
            inspection_id=inspection.inspection_id,
            component_id=component_id,
            classification=Classification.PRESENT,
            unknown_reason=None,
            supporting_evidence_ids=confirmed_corrosion_evidence_ids,
        )

    # Step 5: Do not accept PRESENT based only on the
    # agent's assertion without a confirmed detection.

    if proposal.classification == Classification.PRESENT:
        return _unknown_result(
            inspection,
            component_id,
            UnknownReason.INSUFFICIENT_EVIDENCE,
            proposal.evidence_references,
        )

    # Step 6: Preserve an agent-proposed UNKNOWN.

    if proposal.classification == Classification.UNKNOWN:
        return _unknown_result(
            inspection,
            component_id,
            proposal.unknown_reason,
            proposal.evidence_references,
        )

    # Step 7: ABSENT requires established coverage.

    if target.coverage_status is not True:
        return _unknown_result(
            inspection,
            component_id,
            UnknownReason.INSUFFICIENT_COVERAGE,
        )

    # Step 8: ABSENT requires established detector capability.

    if target.detector_capability is not True:
        return _unknown_result(
            inspection,
            component_id,
            UnknownReason.CAPABILITY_UNVERIFIED,
        )

    # Step 9: All conditions for ABSENT are satisfied.

    return ComponentClassification(
        inspection_id=inspection.inspection_id,
        component_id=component_id,
        classification=Classification.ABSENT,
        unknown_reason=None,
        supporting_evidence_ids=proposal.evidence_references,
    )


def evaluate_inspection(
    inspection: Inspection,
) -> InspectionDecision:
    """
    Evaluate inspection-level unresolved-association thresholds.

    Component classifications are not modified by this function.
    """

    validate_inspection(inspection)

    # Collect distinct targets affected by unresolved detections.
    unresolved_target_ids = set()

    for detection in inspection.detections:
        if detection.association_status == AssociationStatus.UNRESOLVED:
            unresolved_target_ids.update(
                detection.candidate_component_ids
            )

    total_targets = len(inspection.targets)

    primary_targets = {
        target.component_id
        for target in inspection.targets
        if target.role == TargetRole.PRIMARY
    }

    critical_primary_targets = {
        target.component_id
        for target in inspection.targets
        if (
            target.role == TargetRole.PRIMARY
            and target.is_critical
        )
    }

    unresolved_count = len(unresolved_target_ids)

    unresolved_primary_count = len(
        unresolved_target_ids.intersection(primary_targets)
    )

    unresolved_critical_count = len(
        unresolved_target_ids.intersection(critical_primary_targets)
    )

    # Apply the frozen provisional thresholds.
    overall_limit = floor(0.20 * total_targets)
    primary_limit = floor(0.10 * len(primary_targets))

    review_reasons = []

    if unresolved_count > overall_limit:
        review_reasons.append(
            "Overall unresolved-association threshold exceeded."
        )

    if unresolved_primary_count > primary_limit:
        review_reasons.append(
            "Primary unresolved-association threshold exceeded."
        )

    if unresolved_critical_count > 0:
        review_reasons.append(
            "Critical primary target has an unresolved association."
        )

    # Determine the inspection-level status.
    if review_reasons:
        status = InspectionStatus.REVIEW_REQUIRED

    elif unresolved_count > 0:
        status = InspectionStatus.ACCEPTED_WITH_EXCEPTIONS

    else:
        status = InspectionStatus.ACCEPTED

    return InspectionDecision(
        inspection_id=inspection.inspection_id,
        status=status,
        unresolved_association_count=unresolved_count,
        review_reasons=review_reasons,
    )

