#pragma once

#include "environment/environment_state.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace promptbench::intelligence {

struct InspectionDecision {
    std::string inspection_id;
    environment::InspectionStatus status;
    std::size_t unresolved_association_count;
    std::vector<std::string> review_reasons;
};

} // namespace promptbench::intelligence
