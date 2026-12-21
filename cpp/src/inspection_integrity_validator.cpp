#include "intelligence/inspection_integrity_validator.hpp"
#include <cctype>
#include <string>
#include <unordered_set>

namespace promptbench::intelligence {

namespace {

bool isBlank(const std::string& value)
{
    for (unsigned char character : value)
    {
        if (!std::isspace(character))
        {
            return false;
        }
    }

    return true;
}

void addIssue(
    ValidationResult& result,
    ValidationIssueCode code,
    const std::string& message)
{
    result.issues.push_back({code, message});
}

} // anonymous namespace

ValidationResult InspectionIntegrityValidator::validate(const environment::InspectionSnapshot& snapshot) const
{
    ValidationResult result{
        ValidationStatus::VALID,
        {}
    };

    // ---------------------------------------------------------
    // 1. Inspection identity
    // ---------------------------------------------------------

    if (isBlank(snapshot.inspection().inspection_id))
    {
        addIssue(
            result,
            ValidationIssueCode::EMPTY_INSPECTION_ID,
            "Inspection ID must not be empty or whitespace-only."
        );
    }

    // ---------------------------------------------------------
    // 2. Target integrity
    // ---------------------------------------------------------

    std::unordered_set<std::string> target_ids;

    if (snapshot.targets().empty())
    {
        addIssue(
            result,
            ValidationIssueCode::NO_TARGETS,
            "Inspection must contain at least one target."
        );
    }

    for (const auto& target : snapshot.targets())
    {
        const std::string& component_id = target.component_id;

        if (isBlank(component_id))
        {
            addIssue(
                result,
                ValidationIssueCode::EMPTY_TARGET_COMPONENT_ID,
                "Target component ID must not be empty or whitespace-only."
            );

            continue;
        }

        if (!target_ids.insert(component_id).second)
        {
            addIssue(
                result,
                ValidationIssueCode::DUPLICATE_TARGET_COMPONENT_ID,
                "Duplicate target component ID: " + component_id
            );
        }
    }

    // ---------------------------------------------------------
    // 3. Evidence integrity
    // ---------------------------------------------------------

    std::unordered_set<std::string> evidence_ids;

    for (const auto& evidence : snapshot.evidence())
    {
        const std::string& evidence_id = evidence.evidence_id;

        if (isBlank(evidence_id))
        {
            addIssue(
                result,
                ValidationIssueCode::EMPTY_EVIDENCE_ID,
                "Evidence ID must not be empty or whitespace-only."
            );

            continue;
        }

        if (!evidence_ids.insert(evidence_id).second)
        {
            addIssue(
                result,
                ValidationIssueCode::DUPLICATE_EVIDENCE_ID,
                "Duplicate evidence ID: " + evidence_id
            );
        }
    }

    // ---------------------------------------------------------
    // 4. Detection identity and references
    // ---------------------------------------------------------

    std::unordered_set<std::string> detection_ids;

    for (const auto& detection : snapshot.detections())
    {
        const std::string& detection_id = detection.detection_id;

        if (isBlank(detection_id))
        {
            addIssue(
                result,
                ValidationIssueCode::EMPTY_DETECTION_ID,
                "Detection ID must not be empty or whitespace-only."
            );
        }
        else if (!detection_ids.insert(detection_id).second)
        {
            addIssue(
                result,
                ValidationIssueCode::DUPLICATE_DETECTION_ID,
                "Duplicate detection ID: " + detection_id
            );
        }

        if (isBlank(detection.evidence_id) || evidence_ids.find(detection.evidence_id) == evidence_ids.end())
        {
            addIssue(
                result,
                ValidationIssueCode::UNKNOWN_DETECTION_EVIDENCE,
                "Detection '" + detection_id +
                    "' references an empty or unknown evidence ID: " +
                    detection.evidence_id
            );
        }

        // -----------------------------------------------------
        // 5. Candidate component integrity
        // -----------------------------------------------------

        std::unordered_set<std::string> candidate_ids;

        for (const auto& candidate_id : detection.candidate_component_ids)
        {
            if (isBlank(candidate_id))
            {
                addIssue(
                    result,
                    ValidationIssueCode::UNKNOWN_CANDIDATE_COMPONENT,
                    "Detection '" + detection_id +
                        "' contains an empty candidate component ID."
                );

                continue;
            }

            if (!candidate_ids.insert(candidate_id).second)
            {
                addIssue(
                    result,
                    ValidationIssueCode::DUPLICATE_CANDIDATE_COMPONENT_ID,
                    "Detection '" + detection_id +
                        "' contains duplicate candidate component ID: " +
                        candidate_id
                );
            }

            if (target_ids.find(candidate_id) == target_ids.end())
            {
                addIssue(
                    result,
                    ValidationIssueCode::UNKNOWN_CANDIDATE_COMPONENT,
                    "Detection '" + detection_id +
                        "' references an unknown candidate component: " +
                        candidate_id
                );
            }
        }

        // -----------------------------------------------------
        // 6. Association-state integrity
        // -----------------------------------------------------

        switch (detection.association_status)
        {
            case environment::AssociationStatus::RESOLVED:
            {
                if (!detection.associated_component_id.has_value())
                {
                    addIssue(
                        result,
                        ValidationIssueCode::MISSING_RESOLVED_COMPONENT,
                        "Resolved detection '" + detection_id +
                            "' must identify an associated component."
                    );
                }
                else if (target_ids.find(*detection.associated_component_id) == target_ids.end())
                {
                     addIssue(
                         result,
                         ValidationIssueCode::UNKNOWN_RESOLVED_COMPONENT,
                         "Resolved detection '" + detection_id +
                             "' references an unknown component: " +
                                *detection.associated_component_id
                      );
                }

                if (!detection.candidate_component_ids.empty())
                {
                    addIssue(
                        result,
                        ValidationIssueCode::RESOLVED_DETECTION_HAS_CANDIDATES,
                        "Resolved detection '" + detection_id +
                            "' must not contain candidate components."
                    );
                }

                break;
            }

            case environment::AssociationStatus::UNRESOLVED:
            {
                if (detection.associated_component_id.has_value())
                {
                    addIssue(
                        result,
                        ValidationIssueCode::UNRESOLVED_DETECTION_HAS_COMPONENT,
                        "Unresolved detection '" + detection_id +
                            "' must not identify a confirmed component."
                    );
                }

                if (detection.candidate_component_ids.empty())
                {
                    addIssue(
                        result,
                        ValidationIssueCode::UNRESOLVED_DETECTION_MISSING_CANDIDATES,
                        "Unresolved detection '" + detection_id +
                            "' must contain at least one candidate component."
                    );
                }

                break;
            }

            default:
            {
                addIssue(
                    result,
                    ValidationIssueCode::INVALID_ASSOCIATION_STATUS,
                    "Detection '" + detection_id +
                        "' contains an invalid association status."
                );

                break;
            }
        }
    }

    if (!result.issues.empty())
    {
        result.status = ValidationStatus::INVALID;
    }

    return result;
}

} // namespace promptbench::intelligence
