#pragma once

#include "environment/environment_state.hpp"

#include <string>
#include <vector>

namespace promptbench::environment {

struct InspectionData {
    InspectionState inspection;
    std::vector<TargetState> targets;
    std::vector<EvidenceState> evidence;
    std::vector<DetectionState> detections;
};

InspectionData loadInspectionFromJson(const std::string& file_path);

InspectionData loadInspectionFromJsonString(const std::string& json_text);

} // namespace promptbench::environment
