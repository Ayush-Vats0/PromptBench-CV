#pragma once

#include <optional>
#include <string>

namespace promptbench::environment {

enum class ActionStatus {
    SUCCESS,
    REJECTED,
    FAILED,
    UNAVAILABLE
};

struct ActionResult {
    std::string request_id;
    ActionStatus status;
    std::string message;

    std::optional<std::string> output_reference;
};

} // namespace promptbench::environment

