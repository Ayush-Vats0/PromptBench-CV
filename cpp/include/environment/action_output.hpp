#pragma once

#include "environment_state.hpp"

#include <string>
#include <vector>

namespace promptbench::environment {

struct AssociationVerification {
    AssociationStatus status;

    std::string associated_component_id;

    std::vector<std::string> candidate_component_ids;
};

} // namespace promptbench::environment
