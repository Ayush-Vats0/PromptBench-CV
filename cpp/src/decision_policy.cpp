#include "intelligence/decision_policy.hpp"
#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <utility>
#include <stdexcept>

namespace promptbench::intelligence {
namespace {

bool isCorrosion(const std::string& defectType) {
    std::string normalized = defectType;

    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        }
    );

    return normalized == "CORROSION";
}

std::vector<std::string> uniqueEvidenceIds(const std::vector<std::string>& evidenceIds) {
    std::vector<std::string> uniqueIds;
    std::unordered_set<std::string> seen;

    for (const auto& evidenceId : evidenceIds)
    {
        if (seen.insert(evidenceId).second)
        {
            uniqueIds.push_back(evidenceId);
        }
    }

    return uniqueIds;
}

ComponentClassification makeUnknown(
    const std::string& inspectionId,
    const std::string& componentId,
    UnknownReason reason,
    std::vector<std::string> evidenceIds = {}
)
{
    return {
        inspectionId,
        componentId,
        Classification::UNKNOWN,
        reason,
        std::move(evidenceIds)
    };
}

} // namespace

ComponentClassification DecisionPolicy::evaluate(
    const environment::InspectionSnapshot& snapshot,
    const AgentProposal& proposal) const
{
    const auto& inspection = snapshot.inspection();
    const auto& componentId = proposal.component_id;

    const auto targetIt = std::find_if(
        snapshot.targets().begin(),
        snapshot.targets().end(),
        [&componentId](const environment::TargetState& target)
        {
            return target.component_id == componentId;
        });

    // The proposal is expected to have passed SemanticValidator.
    // A missing target therefore indicates a violated caller precondition.
    if (targetIt == snapshot.targets().end())
    {
        throw std::invalid_argument("DecisionPolicy requires a valid proposal referencing an existing target.");
    }

    const auto& target = *targetIt;

    // Step 1: Check for unresolved corrosion associations
    // that could belong to this target.
    std::vector<std::string> unresolvedEvidenceIds;

    for (const auto& detection : snapshot.detections())
    {
        if (isCorrosion(detection.defect_type) && detection.association_status == environment::AssociationStatus::UNRESOLVED &&
            std::find(
                detection.candidate_component_ids.begin(),
                detection.candidate_component_ids.end(),
                componentId) != detection.candidate_component_ids.end())
        {
            unresolvedEvidenceIds.push_back(detection.evidence_id);
        }
    }

    unresolvedEvidenceIds = uniqueEvidenceIds(unresolvedEvidenceIds);

    if (!unresolvedEvidenceIds.empty())
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            UnknownReason::ASSOCIATION_UNRESOLVED,
            std::move(unresolvedEvidenceIds)
        );
    }

    // Step 2: Visibility must be adequate.
    if (target.visibility != environment::VisibilityStatus::ADEQUATE)
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            UnknownReason::INSUFFICIENT_VISIBILITY
        );
    }

    // Step 3: Find confirmed corrosion detections
    // explicitly associated with this target.
    std::vector<std::string> confirmedCorrosionEvidenceIds;

    for (const auto& detection : snapshot.detections())
    {
        if (isCorrosion(detection.defect_type) && detection.association_status == environment::AssociationStatus::RESOLVED &&
            detection.associated_component_id == componentId)
        {
            confirmedCorrosionEvidenceIds.push_back(detection.evidence_id);
        }
    }

    confirmedCorrosionEvidenceIds = uniqueEvidenceIds(confirmedCorrosionEvidenceIds);

    // Step 4: Positive target-specific evidence overrides
    // a contradictory agent proposal.
    if (!confirmedCorrosionEvidenceIds.empty())
    {
        return {
            inspection.inspection_id,
            componentId,
            Classification::PRESENT,
            std::nullopt,
            std::move(confirmedCorrosionEvidenceIds)
        };
    }

    // Step 5: Do not accept PRESENT based only on the
    // agent's assertion without a confirmed detection.
    if (proposal.classification == Classification::PRESENT)
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            UnknownReason::INSUFFICIENT_EVIDENCE,
            proposal.evidence_references
        );
    }

    // Step 6: Preserve an agent-proposed UNKNOWN.
    if (proposal.classification == Classification::UNKNOWN)
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            *proposal.unknown_reason,
            proposal.evidence_references
        );
    }

    // Step 7: ABSENT requires established coverage.
    if (target.coverage_status != true)
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            UnknownReason::INSUFFICIENT_COVERAGE
        );
    }

    // Step 8: ABSENT requires established detector capability.
    if (target.detector_capability != true)
    {
        return makeUnknown(
            inspection.inspection_id,
            componentId,
            UnknownReason::CAPABILITY_UNVERIFIED
        );
    }

    // Step 9: All conditions for ABSENT are satisfied.
    return {
        inspection.inspection_id,
        componentId,
        Classification::ABSENT,
        std::nullopt,
        proposal.evidence_references
    };
}

InspectionDecision DecisionPolicy::evaluateInspection(const environment::InspectionSnapshot& snapshot) const
{
    const auto& targets = snapshot.targets();
    const auto& detections = snapshot.detections();

    std::unordered_set<std::string> unresolved_target_ids;
    std::unordered_set<std::string> primary_target_ids;
    std::unordered_set<std::string> critical_primary_target_ids;

    for (const auto& target : targets)
    {
        if (target.role == environment::TargetRole::PRIMARY)
        {
            primary_target_ids.insert(target.component_id);

            if (target.is_critical)
            {
                critical_primary_target_ids.insert(target.component_id);
            }
        }
    }

    for (const auto& detection : detections)
    {
        if (detection.association_status != environment::AssociationStatus::UNRESOLVED)
        {
            continue;
        }

        for (const auto& candidate_id : detection.candidate_component_ids)
        {
            unresolved_target_ids.insert(candidate_id);
        }
    }

    std::size_t unresolved_primary_count = 0;
    std::size_t unresolved_critical_count = 0;

    for (const auto& component_id : unresolved_target_ids)
    {
        if (primary_target_ids.count(component_id) > 0)
        {
            ++unresolved_primary_count;
        }

        if (critical_primary_target_ids.count(component_id) > 0)
        {
            ++unresolved_critical_count;
        }
    }

    const std::size_t unresolved_count = unresolved_target_ids.size();
    const std::size_t total_targets = targets.size();
    const std::size_t primary_count = primary_target_ids.size();

    const std::size_t overall_limit = total_targets / 5;
    const std::size_t primary_limit = primary_count / 10;

    std::vector<std::string> review_reasons;

    if (unresolved_count > overall_limit)
    {
        review_reasons.emplace_back("Overall unresolved-association threshold exceeded.");
    }

    if (unresolved_primary_count > primary_limit)
    {
        review_reasons.emplace_back("Primary unresolved-association threshold exceeded.");
    }

    if (unresolved_critical_count > 0)
    {
        review_reasons.emplace_back("Critical primary target has an unresolved association.");
    }

    environment::InspectionStatus status;

    if (!review_reasons.empty())
    {
        status = environment::InspectionStatus::REVIEW_REQUIRED;
    }
    else if (unresolved_count > 0)
    {
        status = environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS;
    }
    else
    {
        status = environment::InspectionStatus::ACCEPTED;
    }

    return InspectionDecision{
        snapshot.inspection().inspection_id,
        status,
        unresolved_count,
        std::move(review_reasons)
    };
}

} // namespace promptbench::intelligence
