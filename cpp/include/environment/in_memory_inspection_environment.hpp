#pragma once

#include "environment_state.hpp"
#include "inspection_environment.hpp"

#include <vector>

namespace promptbench::environment {

class InMemoryInspectionEnvironment final
    : public InspectionEnvironment {

public:
    InMemoryInspectionEnvironment(
        InspectionState inspection,
        std::vector<TargetState> targets,
        std::vector<EvidenceState> evidence,
        std::vector<DetectionState> detections
    );

    Observation observe() const override;

    InspectionSnapshot snapshot() const override;

    ActionResult execute(const ActionRequest& request) override;

private:
    InspectionState inspection_;

    std::vector<TargetState> targets_;
    std::vector<EvidenceState> evidence_;
    std::vector<DetectionState> detections_;
    std::vector<ReinspectionRequest> reinspection_requests_;
    std::vector<ClassificationProposal> classification_proposals_;
    std::vector<ReviewRequest> review_requests_;
};

} // namespace promptbench::environment
