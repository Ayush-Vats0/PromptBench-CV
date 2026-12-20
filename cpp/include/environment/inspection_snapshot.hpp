#pragma once

#include "environment_state.hpp"

#include <vector>

namespace promptbench::environment {

class InspectionSnapshot {
public:
    InspectionSnapshot(
        InspectionState inspection,
        std::vector<TargetState> targets,
        std::vector<EvidenceState> evidence,
        std::vector<DetectionState> detections
    );

    const InspectionState& inspection() const noexcept;
    const std::vector<TargetState>& targets() const noexcept;
    const std::vector<EvidenceState>& evidence() const noexcept;
    const std::vector<DetectionState>& detections() const noexcept;

private:
    InspectionState inspection_;
    std::vector<TargetState> targets_;
    std::vector<EvidenceState> evidence_;
    std::vector<DetectionState> detections_;
};

} // namespace promptbench::environment
