#pragma once

#include <string>
#include <vector>
#include <optional>

namespace promptbench::environment {

struct TargetObservation {
    std::string component_id;
    std::string role;
    std::string visibility;
    bool is_critical;
    std::optional<bool> coverage_status;
    std::optional<bool> detector_capability;
};

struct Observation {
    std::string inspection_id;
    std::vector<TargetObservation> targets;
    std::vector<std::string> available_evidence_ids;
    std::vector<std::string> available_actions;
    std::string inspection_status;
};

} // namespace promptbench::environment

