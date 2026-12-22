#pragma once

#include "environment/environment_state.hpp"
#include "intelligence/agent_proposal.hpp"
#include <cstddef>
#include <map>
#include <optional>

namespace promptbench::evaluation {

struct MetricValue
{
    std::size_t numerator{0};
    std::size_t denominator{0};

    // Empty when the denominator is zero.
    std::optional<double> value;
};

struct ConfusionMatrix
{
    std::size_t true_positives{0};
    std::size_t false_positives{0};
    std::size_t true_negatives{0};
    std::size_t false_negatives{0};
};

struct InspectionStatusComparison
{
    environment::InspectionStatus actual;
    environment::InspectionStatus expected;
};

struct EvaluationResult
{
    // Number of component results included in this evaluation.
    std::size_t component_results_evaluated{0};

    // Target population and unresolved-association breakdown.
    std::size_t total_target_count{0};
    std::size_t primary_target_count{0};
    std::size_t critical_primary_target_count{0};

    std::size_t unresolved_association_count{0};
    std::size_t unresolved_primary_count{0};
    std::size_t unresolved_critical_primary_count{0};

    // Cases eligible for definitive binary classification metrics.
    std::size_t binary_classification_cases_evaluated{0};

    // Cases excluded because definitive classification was not expected.
    std::size_t non_definitive_cases_excluded{0};

    // UNKNOWN classifications are reported separately.
    std::size_t unknown_count{0};

    std::map<intelligence::UnknownReason, std::size_t> unknown_reason_counts;

    ConfusionMatrix confusion_matrix;

    MetricValue precision;
    MetricValue recall;
    MetricValue f1;
    MetricValue false_positive_rate;
    MetricValue unknown_rate;
    MetricValue schema_compliance;
    MetricValue semantic_compliance;
    MetricValue target_association_accuracy;
    MetricValue scope_violation_rate;
    MetricValue unresolved_association_rate;
    MetricValue inspection_status_accuracy;
};

} // namespace promptbench::evaluation
