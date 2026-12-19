#pragma once

#include <optional>
#include <string>

namespace promptbench::environment {

enum class ActionType {
    INSPECT_TARGET,
    RETRIEVE_EVIDENCE,
    INSPECT_DETECTION,
    VERIFY_ASSOCIATION,
    REQUEST_REINSPECTION,
    SUBMIT_CLASSIFICATION,
    ESCALATE_REVIEW
};

struct ActionRequest {
    std::string request_id;
    ActionType action_type;

    std::optional<std::string> target_component_id;
    std::optional<std::string> evidence_id;
    std::optional<std::string> detection_id;
    std::optional<std::string> proposed_classification;
    std::optional<std::string> reason;
};

} // namespace promptbench::environment

