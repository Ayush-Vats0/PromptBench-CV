#pragma once

#include "action_output.hpp"

#include <optional>
#include <string>
#include <variant>

namespace promptbench::environment {

enum class ActionStatus {
    SUCCESS,
    REJECTED,
    FAILED,
    UNAVAILABLE
};

using ActionOutput = std::variant<
    std::monostate,
    TargetState,
    EvidenceState,
    DetectionState,
    AssociationVerification,
    ReinspectionRequest,
    ClassificationProposal,
    ReviewRequest
>;

struct ActionResult {
    std::string request_id;

    ActionStatus status;

    std::string message;

    ActionOutput output;
};

} // namespace promptbench::environment
