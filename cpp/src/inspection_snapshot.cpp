#include "environment/inspection_snapshot.hpp"

#include <utility>

namespace promptbench::environment {

InspectionSnapshot::InspectionSnapshot(
    InspectionState inspection,
    std::vector<TargetState> targets,
    std::vector<EvidenceState> evidence,
    std::vector<DetectionState> detections
)
    : inspection_(std::move(inspection)),
      targets_(std::move(targets)),
      evidence_(std::move(evidence)),
      detections_(std::move(detections))
{
}

const InspectionState& InspectionSnapshot::inspection() const noexcept {
    return inspection_;
}

const std::vector<TargetState>& InspectionSnapshot::targets() const noexcept {
    return targets_;
}

const std::vector<EvidenceState>& InspectionSnapshot::evidence() const noexcept {
    return evidence_;
}

const std::vector<DetectionState>& InspectionSnapshot::detections() const noexcept {
    return detections_;
}

} // namespace promptbench::environment
