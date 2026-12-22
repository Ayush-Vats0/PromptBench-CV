#pragma once

#include "environment/environment_state.hpp"
#include <string>

namespace promptbench::evaluation {

struct TargetEvaluationMetadata
{
    std::string component_id;

    environment::TargetRole role;

    bool is_critical{false};
};

} // namespace promptbench::evaluation

