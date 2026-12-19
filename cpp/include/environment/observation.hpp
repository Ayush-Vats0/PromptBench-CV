#pragma once

#include <string>
#include <vector>

namespace promptbench::environment {

struct TargetObservation {
    std::string component_id;
    std::string role;
    std::string visibility;
    bool is_critical;
    bool coverage_status;
    bool detector_capability;
};

struct Observation {
    std::string inspection_id;
    std::vector<TargetObservation> targets;
    std::vector<std::string> available_evidence_ids;
    std::vector<std::string> available_actions;
    std::string inspection_status;
};

} // namespace promptbench::environment

