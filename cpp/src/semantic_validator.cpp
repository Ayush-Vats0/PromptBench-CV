#include "intelligence/semantic_validator.hpp"

#include <unordered_set>

namespace promptbench::intelligence {
namespace {

bool isNonEmpty(const std::string& value) {
    return !value.empty() && value.find_first_not_of(" \t\n\r\f\v") != std::string::npos;
}

bool isValidClassification(Classification classification) {
    switch (classification) {
        case Classification::PRESENT:
        case Classification::ABSENT:
        case Classification::UNKNOWN:
            return true;
    }

    return false;
}

bool isValidUnknownReason(UnknownReason reason) {
    switch (reason) {
        case UnknownReason::INSUFFICIENT_VISIBILITY:
        case UnknownReason::INSUFFICIENT_COVERAGE:
        case UnknownReason::CAPABILITY_UNVERIFIED:
        case UnknownReason::ASSOCIATION_UNRESOLVED:
        case UnknownReason::INSUFFICIENT_EVIDENCE:
        case UnknownReason::OTHER:
            return true;
    }

    return false;
}

} // namespace

ValidationResult SemanticValidator::validate(
    const environment::InspectionSnapshot& snapshot,
    const AgentProposal& proposal) const {
    ValidationResult result{
        ValidationStatus::VALID,
        {}
    };

    const auto addIssue = [&result](
        ValidationIssueCode code,
        const std::string& message
    ) {
        result.issues.push_back({code, message});
        result.status = ValidationStatus::INVALID;
    };

    // Validate proposal identifiers.
    if (!isNonEmpty(proposal.inspection_id))
    {
        addIssue(
            ValidationIssueCode::EMPTY_INSPECTION_ID,
            "Proposal inspection ID must not be empty.");
    }
    else if (proposal.inspection_id != snapshot.inspection().inspection_id)
    {
        addIssue(
            ValidationIssueCode::INSPECTION_MISMATCH,
            "Proposal inspection ID does not match the supplied snapshot.");
    }

    if (!isNonEmpty(proposal.component_id))
    {
        addIssue(
            ValidationIssueCode::EMPTY_COMPONENT_ID,
            "Proposal component ID must not be empty.");
    }

    // Check whether the proposed component exists.
    bool componentExists = false;

    if (isNonEmpty(proposal.component_id))
    {
        for (const auto& target : snapshot.targets())
        {
            if (target.component_id == proposal.component_id)
            {
                componentExists = true;
                break;
            }
        }

        if (!componentExists)
        {
            addIssue(
                ValidationIssueCode::UNKNOWN_COMPONENT,
                "Proposal references an unknown component.");
        }
    }

    // Validate classification and unknown reason.
    const bool classificationValid = isValidClassification(proposal.classification);

    if (!classificationValid)
    {
        addIssue(
            ValidationIssueCode::INVALID_CLASSIFICATION,
            "Proposal contains an invalid classification value.");
    }

    bool unknownReasonValid = true;

    if (proposal.unknown_reason.has_value())
    {
        unknownReasonValid = isValidUnknownReason(*proposal.unknown_reason);

        if (!unknownReasonValid)
        {
            addIssue(
                ValidationIssueCode::INVALID_UNKNOWN_REASON,
                "Proposal contains an invalid unknown reason.");
        }
    }

    const bool isUnknown = classificationValid && proposal.classification == Classification::UNKNOWN;

    if (isUnknown && !proposal.unknown_reason.has_value())
    {
        addIssue(
            ValidationIssueCode::MISSING_UNKNOWN_REASON,
            "UNKNOWN classification requires an unknown reason.");
    }
    else if (
        classificationValid &&
        !isUnknown &&
        proposal.unknown_reason.has_value() &&
        unknownReasonValid)
      {
        addIssue(
            ValidationIssueCode::UNEXPECTED_UNKNOWN_REASON,
            "Only UNKNOWN classification may contain an unknown reason.");
    }

    // PRESENT classification requires supporting evidence.
    if (
        classificationValid &&
        proposal.classification == Classification::PRESENT &&
        proposal.evidence_references.empty()
    ) {
        addIssue(
            ValidationIssueCode::MISSING_PRESENT_EVIDENCE,
            "PRESENT classification requires supporting evidence."
        );
    }

    // Validate evidence references and their target associations.
    std::unordered_set<std::string> seenEvidenceReferences;

    for (const auto& evidenceId : proposal.evidence_references)
    {
        if (!isNonEmpty(evidenceId))
        {
            addIssue(
                ValidationIssueCode::EMPTY_EVIDENCE_REFERENCE,
                "Evidence references must not be empty.");
            continue;
        }

        if (!seenEvidenceReferences.insert(evidenceId).second)
        {
            addIssue(
                ValidationIssueCode::DUPLICATE_EVIDENCE_REFERENCE,
                "Proposal contains a duplicate evidence reference.");
            continue;
        }

        bool evidenceExists = false;

        for (const auto& evidence : snapshot.evidence())
        {
            if (evidence.evidence_id == evidenceId)
            {
                evidenceExists = true;
                break;
            }
        }

        if (!evidenceExists)
        {
            addIssue(
                ValidationIssueCode::UNKNOWN_EVIDENCE,
                "Proposal references evidence that does not exist.");
            continue;
        }

        // Find detections linked to this evidence.
        bool hasLinkedDetection = false;
        bool supportsTarget = false;

        for (const auto& detection : snapshot.detections())
        {
            if (detection.evidence_id != evidenceId)
            {
                continue;
            }

            hasLinkedDetection = true;

            if (detection.association_status == environment::AssociationStatus::RESOLVED && detection.associated_component_id == proposal.component_id)
            {
                supportsTarget = true;
                break;
            }

            if (isUnknown && detection.association_status == environment::AssociationStatus::UNRESOLVED)
            {
                for (const auto& candidateId : detection.candidate_component_ids)
                {
                    if (candidateId == proposal.component_id)
                    {
                        supportsTarget = true;
                        break;
                    }
                }

                if (supportsTarget)
                {
                    break;
                }
            }
        }

        // Evidence without linked detections is permitted.
        // If linked detections exist, at least one must support the target.
        if (hasLinkedDetection && !supportsTarget)
        {
            addIssue(
                ValidationIssueCode::EVIDENCE_TARGET_MISMATCH,
                "Evidence is not attributable to the proposed target.");
        }
    }

    return result;
}

} // namespace promptbench::intelligence
