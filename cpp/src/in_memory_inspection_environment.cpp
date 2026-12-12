#include "environment/in_memory_inspection_environment.hpp"

#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>

namespace promptbench::environment {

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
    if (inspection_.inspection_id.empty()) {
        throw std::invalid_argument(
            "Inspection ID cannot be empty."
        );
    }

    std::unordered_set<std::string> target_ids;

    for (const auto& target : targets_) {
        if (target.component_id.empty()) {
            throw std::invalid_argument(
                "Target component ID cannot be empty."
            );
        }

        if (!target_ids.insert(target.component_id).second) {
            throw std::invalid_argument(
                "Duplicate target component ID."
            );
        }
    }

    std::unordered_set<std::string> evidence_ids;

    for (const auto& item : evidence_) {
        if (item.evidence_id.empty()) {
            throw std::invalid_argument(
                "Evidence ID cannot be empty."
            );
        }

        if (!evidence_ids.insert(item.evidence_id).second) {
            throw std::invalid_argument(
                "Duplicate evidence ID."
            );
        }
    }

    std::unordered_set<std::string> detection_ids;

    for (const auto& detection : detections_) {
        if (detection.detection_id.empty()) {
            throw std::invalid_argument(
                "Detection ID cannot be empty."
            );
        }

        if (!detection_ids.insert(detection.detection_id).second) {
            throw std::invalid_argument(
                "Duplicate detection ID."
            );
        }

        if (evidence_ids.find(detection.evidence_id)
            == evidence_ids.end()) {
            throw std::invalid_argument(
                "Detection references unknown evidence."
            );
        }

        if (detection.association_status
            == AssociationStatus::RESOLVED) {

            if (detection.associated_component_id.empty()) {
                throw std::invalid_argument(
                    "Resolved detection requires a target ID."
                );
            }

            if (target_ids.find(detection.associated_component_id)
                == target_ids.end()) {
                throw std::invalid_argument(
                    "Resolved detection references unknown target."
                );
            }

            if (!detection.candidate_component_ids.empty()) {
                throw std::invalid_argument(
                    "Resolved detection cannot have candidate targets."
                );
            }
        }
        else if (detection.association_status
                 == AssociationStatus::UNRESOLVED) {

            if (!detection.associated_component_id.empty()) {
                throw std::invalid_argument(
                    "Unresolved detection cannot have a resolved target ID."
                );
            }

            if (detection.candidate_component_ids.empty()) {
                throw std::invalid_argument(
                    "Unresolved detection requires candidate targets."
                );
            }

            for (const auto& candidate :
                 detection.candidate_component_ids) {

                if (target_ids.find(candidate) == target_ids.end()) {
                    throw std::invalid_argument(
                        "Detection references unknown candidate target."
                    );
                }
            }
        }
    }
}

Observation InMemoryInspectionEnvironment::observe() const
{
    return Observation{};
}

ActionResult InMemoryInspectionEnvironment::execute(
    const ActionRequest& request
)
{
    return ActionResult{
        request.request_id,
        ActionStatus::UNAVAILABLE,
        "Action execution is not implemented yet.",
        std::nullopt
    };
}

} // namespace promptbench::environment

