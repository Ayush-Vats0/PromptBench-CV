#include "environment/in_memory_inspection_environment.hpp"
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <variant>

namespace promptbench::environment {

namespace {

ActionResult rejected(
    const std::string& request_id,
    const std::string& message
)
{
    return ActionResult{
        request_id,
        ActionStatus::REJECTED,
        message,
        std::monostate{}
    };
}

bool hasOnlyTarget(const ActionRequest& request)
{
    return request.target_component_id.has_value()
        && !request.evidence_id.has_value()
        && !request.detection_id.has_value()
        && !request.proposed_classification.has_value()
        && !request.reason.has_value();
}

bool hasOnlyEvidence(const ActionRequest& request)
{
    return !request.target_component_id.has_value()
        && request.evidence_id.has_value()
        && !request.detection_id.has_value()
        && !request.proposed_classification.has_value()
        && !request.reason.has_value();
}

bool hasOnlyDetection(const ActionRequest& request)
{
    return !request.target_component_id.has_value()
        && !request.evidence_id.has_value()
        && request.detection_id.has_value()
        && !request.proposed_classification.has_value()
        && !request.reason.has_value();
}

bool hasOnlyClassification(const ActionRequest& request)
{
    return request.target_component_id.has_value()
        && !request.evidence_id.has_value()
        && !request.detection_id.has_value()
        && request.proposed_classification.has_value()
        && !request.reason.has_value();
}

bool hasOnlyReason(const ActionRequest& request)
{
    return request.target_component_id.has_value()
        && !request.evidence_id.has_value()
        && !request.detection_id.has_value()
        && !request.proposed_classification.has_value()
        && request.reason.has_value();
}

bool isValidAssociationStatus(AssociationStatus status)
{
    switch (status)
    {
        case AssociationStatus::RESOLVED:
        case AssociationStatus::UNRESOLVED:
            return true;
    }

    return false;
}

bool isValidInspectionStatus(InspectionStatus status)
{
    switch (status)
    {
        case InspectionStatus::ACCEPTED:
        case InspectionStatus::ACCEPTED_WITH_EXCEPTIONS:
        case InspectionStatus::REVIEW_REQUIRED:
            return true;
    }

    return false;
}

bool isValidTargetRole(TargetRole role)
{
    switch (role)
    {
        case TargetRole::PRIMARY:
        case TargetRole::SUPPLEMENTARY:
            return true;
    }

    return false;
}

bool isValidVisibilityStatus(VisibilityStatus status)
{
    switch (status)
    {
        case VisibilityStatus::ADEQUATE:
        case VisibilityStatus::INADEQUATE:
        case VisibilityStatus::UNKNOWN:
            return true;
    }

    return false;
}

std::string toString(TargetRole role)
{
    switch (role) {
        case TargetRole::PRIMARY:
            return "PRIMARY";

        case TargetRole::SUPPLEMENTARY:
            return "SUPPLEMENTARY";
    }

    throw std::logic_error("Invalid target role.");
}

std::string toString(InspectionStatus status)
{
    switch (status) {
        case InspectionStatus::ACCEPTED:
            return "ACCEPTED";

        case InspectionStatus::ACCEPTED_WITH_EXCEPTIONS:
            return "ACCEPTED_WITH_EXCEPTIONS";

        case InspectionStatus::REVIEW_REQUIRED:
            return "REVIEW_REQUIRED";
    }

    throw std::logic_error("Invalid inspection status.");
}

std::string toString(VisibilityStatus visibility)
{
    switch (visibility) {
        case VisibilityStatus::ADEQUATE:
            return "ADEQUATE";

        case VisibilityStatus::INADEQUATE:
            return "INADEQUATE";

        case VisibilityStatus::UNKNOWN:
            return "UNKNOWN";
    }

    throw std::logic_error("Invalid visibility status.");
}

} // namespace

InMemoryInspectionEnvironment::InMemoryInspectionEnvironment(
    InspectionState inspection,
    std::vector<TargetState> targets,
    std::vector<EvidenceState> evidence,
    std::vector<DetectionState> detections
)
    : inspection_(std::move(inspection)),
      targets_(std::move(targets)),
      evidence_(std::move(evidence)),
      detections_(std::move(detections))
{
    if (inspection_.inspection_id.empty())
    {
        throw std::invalid_argument("Inspection ID cannot be empty.");
    }

    if (!inspection_.status.has_value() || !isValidInspectionStatus(*inspection_.status))
    {
        throw std::invalid_argument("Operational inspection must contain a valid status.");
    }

    std::unordered_set<std::string> target_ids;

    for (const auto& target : targets_)
    {

        if (!isValidVisibilityStatus(target.visibility))
        {
             throw std::invalid_argument("Target contains an invalid visibility status.");
        }

        if (!isValidTargetRole(target.role))
        {
            throw std::invalid_argument("Target contains an invalid role.");
        }

        if (target.component_id.empty())
        {
            throw std::invalid_argument("Target component ID cannot be empty.");
        }

        if (!target_ids.insert(target.component_id).second)
        {
            throw std::invalid_argument("Duplicate target component ID.");
        }
    }

    std::unordered_set<std::string> evidence_ids;

    for (const auto& item : evidence_)
    {
        if (item.evidence_id.empty())
        {
            throw std::invalid_argument("Evidence ID cannot be empty.");
        }

        if (!evidence_ids.insert(item.evidence_id).second)
        {
            throw std::invalid_argument("Duplicate evidence ID.");
        }
    }

    std::unordered_set<std::string> detection_ids;

    for (const auto& detection : detections_)
    {

        if (!isValidAssociationStatus(detection.association_status))
        {
            throw std::invalid_argument("Detection contains an invalid association status.");
        }

        if (detection.detection_id.empty())
        {
            throw std::invalid_argument("Detection ID cannot be empty.");
        }

        if (!detection_ids.insert(detection.detection_id).second)
        {
            throw std::invalid_argument("Duplicate detection ID.");
        }

        if (evidence_ids.find(detection.evidence_id) == evidence_ids.end())
        {
            throw std::invalid_argument("Detection references unknown evidence.");
        }

        if (detection.association_status == AssociationStatus::RESOLVED)
        {

            if (!detection.associated_component_id.has_value())
            {
                throw std::invalid_argument("Resolved detection requires a target ID.");
            }

            if (target_ids.find(*detection.associated_component_id) == target_ids.end())
            {
                throw std::invalid_argument("Resolved detection references unknown target.");
            }

            if (!detection.candidate_component_ids.empty())
            {
                throw std::invalid_argument("Resolved detection cannot have candidate targets.");
            }
        }
        else if (detection.association_status == AssociationStatus::UNRESOLVED)
        {

            if (detection.associated_component_id.has_value())
            {
                throw std::invalid_argument("Unresolved detection cannot have a resolved target ID.");
            }

            if (detection.candidate_component_ids.empty())
            {
                throw std::invalid_argument("Unresolved detection requires candidate targets.");
            }

            std::unordered_set<std::string> candidate_ids;

            for (const auto& candidate : detection.candidate_component_ids)
            {

                 if (target_ids.find(candidate) == target_ids.end())
                 {
                     throw std::invalid_argument("Detection references unknown candidate target.");
                 }

                 if (!candidate_ids.insert(candidate).second)
                 {
                     throw std::invalid_argument("Detection contains duplicate candidate target IDs.");
                 }
            }
        }
    }
}

Observation InMemoryInspectionEnvironment::observe() const
{
    Observation observation;

    observation.inspection_id = inspection_.inspection_id;

    observation.inspection_status = toString(*inspection_.status);

    for (const auto& target : targets_)
    {
        observation.targets.push_back(
            TargetObservation{
                target.component_id,
                toString(target.role),
                toString(target.visibility),
                target.is_critical,
                target.coverage_status,
                target.detector_capability
            }
        );
    }

    for (const auto& item : evidence_)
    {
        observation.available_evidence_ids.push_back(item.evidence_id);
    }

    observation.available_actions = {
        "INSPECT_TARGET",
        "RETRIEVE_EVIDENCE",
        "INSPECT_DETECTION",
        "VERIFY_ASSOCIATION",
        "REQUEST_REINSPECTION",
        "SUBMIT_CLASSIFICATION",
        "ESCALATE_REVIEW"
    };

    return observation;
}

InspectionSnapshot InMemoryInspectionEnvironment::snapshot() const
{
    return InspectionSnapshot{
        inspection_,
        targets_,
        evidence_,
        detections_
    };
}

ActionResult InMemoryInspectionEnvironment::execute(
    const ActionRequest& request
)
{
    if (request.request_id.empty())
    {
        return rejected(
            request.request_id,
            "Request ID cannot be empty."
        );
    }

    switch (request.action_type)
    {

        case ActionType::INSPECT_TARGET:
        {
            if (!hasOnlyTarget(request) || request.target_component_id->empty())
            {
                return rejected(
                    request.request_id,
                    "INSPECT_TARGET requires only a valid target component ID."
                );
            }

            for (const auto& target : targets_)
            {
                if (target.component_id == *request.target_component_id)
                {

                    return ActionResult{
                        request.request_id,
                        ActionStatus::SUCCESS,
                        "Target inspection data retrieved.",
                        target
                    };
                }
            }

            return rejected(
                request.request_id,
                "Unknown target component ID."
            );
        }

        case ActionType::RETRIEVE_EVIDENCE:
        {
            if (!hasOnlyEvidence(request) || request.evidence_id->empty())
            {
                return rejected(
                    request.request_id,
                    "RETRIEVE_EVIDENCE requires only a valid evidence ID."
                );
            }

            for (const auto& item : evidence_)
            {
                if (item.evidence_id == *request.evidence_id)
                {
                    return ActionResult{
                        request.request_id,
                        ActionStatus::SUCCESS,
                        "Evidence record retrieved.",
                        item
                    };
                }
            }

            return rejected(
                request.request_id,
                "Unknown evidence ID."
            );
        }

        case ActionType::INSPECT_DETECTION:
        {
            if (!hasOnlyDetection(request) || request.detection_id->empty())
            {
                return rejected(
                    request.request_id,
                    "INSPECT_DETECTION requires only a valid detection ID."
                );
            }

            for (const auto& detection : detections_)
            {
                if (detection.detection_id == *request.detection_id)
                {
                    return ActionResult{
                        request.request_id,
                        ActionStatus::SUCCESS,
                        "Detection record retrieved.",
                        detection
                    };
                }
            }

            return rejected(
                request.request_id,
                "Unknown detection ID."
            );
        }

        case ActionType::VERIFY_ASSOCIATION:
        {
            if (!hasOnlyDetection(request) || request.detection_id->empty())
            {
                return rejected(
                    request.request_id,
                    "VERIFY_ASSOCIATION requires only a valid detection ID."
                );
            }

            for (const auto& detection : detections_)
            {
                if (detection.detection_id == *request.detection_id)
                {
                    AssociationVerification verification{
                        detection.association_status,
                        detection.associated_component_id.value_or(""),
                        detection.candidate_component_ids
                    };

                    return ActionResult{
                        request.request_id,
                        ActionStatus::SUCCESS,
                        "Detection association verified.",
                        verification
                    };
                }
            }

            return rejected(
                request.request_id,
                "Unknown detection ID."
            );
        }

          case ActionType::REQUEST_REINSPECTION:
          {
              if (!hasOnlyTarget(request) || request.target_component_id->empty())
              {
                 return rejected(
                     request.request_id,
                     "REQUEST_REINSPECTION requires only a valid target component ID."
                 );
               }

               bool target_exists = false;

               for (const auto& target : targets_)
               {
                   if (target.component_id == *request.target_component_id)
                   {
                       target_exists = true;
                            break;
                   }
               }

               if (!target_exists)
               {
                  return rejected(
                      request.request_id,
                      "Unknown target component ID."
                  );
               }

               ReinspectionRequest reinspection{
                   request.request_id,
                   *request.target_component_id
               };

               reinspection_requests_.push_back(reinspection);

               return ActionResult{
                   request.request_id,
                   ActionStatus::SUCCESS,
                   "Reinspection request recorded.",
                   reinspection
               };
           }

           case ActionType::SUBMIT_CLASSIFICATION:
           {
               if (!hasOnlyClassification(request) || request.target_component_id->empty() || request.proposed_classification->empty())
               {
                  return rejected(
                      request.request_id,
                      "SUBMIT_CLASSIFICATION requires a target ID and classification only."
                  );
               }

               const std::string& classification = *request.proposed_classification;

               if (classification != "PRESENT" && classification != "ABSENT" && classification != "UNKNOWN")
               {
                 return rejected(
                     request.request_id,
                     "Unsupported classification value."
                 );
               }

               bool target_exists = false;

               for (const auto& target : targets_)
               {
                  if (target.component_id == *request.target_component_id)
                  {
                      target_exists = true;
                     break;
                  }
                }

               if (!target_exists)
               {
                 return rejected(
                     request.request_id,
                     "Unknown target component ID."
                 );
               }

               ClassificationProposal proposal{
                   request.request_id,
                   *request.target_component_id,
                   classification
               };

               classification_proposals_.push_back(proposal);

               return ActionResult{
                   request.request_id,
                   ActionStatus::SUCCESS,
                   "Classification proposal recorded; not yet accepted.",
                   proposal
               };
            }

            case ActionType::ESCALATE_REVIEW:
            {
                if (!hasOnlyReason(request) || request.target_component_id->empty() || request.reason->empty())
                {
                  return rejected(
                      request.request_id,
                      "ESCALATE_REVIEW requires a target ID and nonempty reason only."
                  );
                }

                bool target_exists = false;

                for (const auto& target : targets_)
                {
                    if (target.component_id == *request.target_component_id)
                    {
                        target_exists = true;
                       break;
                    }
                 }

                 if (!target_exists)
                 {
                   return rejected(
                       request.request_id,
                       "Unknown target component ID."
                   );
                 }

                 ReviewRequest review{
                     request.request_id,
                     *request.target_component_id,
                     *request.reason
                 };

                 review_requests_.push_back(review);

                 inspection_.status = InspectionStatus::REVIEW_REQUIRED;

                 return ActionResult{
                     request.request_id,
                     ActionStatus::SUCCESS,
                     "Review request recorded; inspection requires review.",
                     review
                 };
             }
         }

         return rejected(
             request.request_id,
             "Unknown action type."
         );
    }

} // namespace promptbench::environment
