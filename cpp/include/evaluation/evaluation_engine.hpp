#pragma once

#include "evaluation/evaluation_result.hpp"
#include "evaluation/ground_truth.hpp"
#include "intelligence/component_classification.hpp"
#include "evaluation/evaluation_observation.hpp"
#include <vector>

namespace promptbench::evaluation {

class EvaluationEngine {
public:
    EvaluationResult evaluate(
        const std::vector<intelligence::ComponentClassification>& component_results,
        const std::vector<ComponentGroundTruth>& ground_truth,
        const std::vector<InspectionStatusComparison>& inspection_status_results = {},
        const std::vector<EvaluationObservation>& observations = {}
      ) const;
};

} // namespace promptbench::evaluation
