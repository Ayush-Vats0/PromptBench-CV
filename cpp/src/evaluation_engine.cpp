#include "evaluation/evaluation_engine.hpp"
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace promptbench::evaluation {

namespace {

void calculateMetric(
    MetricValue& metric,
    std::size_t numerator,
    std::size_t denominator
)
{
    metric.numerator = numerator;
    metric.denominator = denominator;

    if (denominator == 0)
    {
        metric.value = std::nullopt;
        return;
    }

    metric.value = static_cast<double>(numerator) / static_cast<double>(denominator);
}

} // namespace

EvaluationResult EvaluationEngine::evaluate(
    const std::vector<intelligence::ComponentClassification>& component_results,
    const std::vector<ComponentGroundTruth>& ground_truth,
    const std::vector<TargetEvaluationMetadata>& target_metadata,
    const std::vector<std::string>& unresolved_component_ids,
    const std::vector<InspectionStatusComparison>& inspection_status_results,
    const std::vector<EvaluationObservation>& observations
) const
{

    EvaluationResult result;

    result.component_results_evaluated = component_results.size();

     // Index target metadata by component ID.
    std::unordered_map<std::string, const TargetEvaluationMetadata*> target_metadata_by_id;

    for (const auto& metadata : target_metadata)
    {
        if (metadata.component_id.empty())
        {
           throw std::invalid_argument("Target metadata contains an empty component ID");
        }

        if (metadata.role != environment::TargetRole::PRIMARY && metadata.role != environment::TargetRole::SUPPLEMENTARY)
        {
            throw std::invalid_argument("Invalid target role for component: " + metadata.component_id);
        }

        if (!target_metadata_by_id.emplace(metadata.component_id, &metadata).second)
        {
            throw std::invalid_argument("Duplicate component ID in target metadata: " + metadata.component_id);
        }
    }

    // Target metadata must correspond exactly to evaluated components.
    if (target_metadata_by_id.size() != component_results.size())
    {
        throw std::invalid_argument("Target metadata and component results have different sizes");
    }

    for (const auto& component : component_results)
    {
        if (target_metadata_by_id.find(component.component_id) == target_metadata_by_id.end())
        {
           throw std::invalid_argument("Missing target metadata for component: " + component.component_id);
        }
    }

    // Calculate target population counts.
    result.total_target_count = target_metadata.size();

    for (const auto& metadata : target_metadata)
    {
        if (metadata.role == environment::TargetRole::PRIMARY)
        {
           ++result.primary_target_count;

           if (metadata.is_critical)
           {
               ++result.critical_primary_target_count;
           }
        }
    }

    // Index ground-truth records by component ID.
    std::unordered_map<std::string, const ComponentGroundTruth*> ground_truth_by_id;

    for (const auto& truth : ground_truth)
    {
        if (!ground_truth_by_id.emplace(truth.component_id, &truth).second)
        {
            throw std::invalid_argument("Duplicate component ID in ground truth: " + truth.component_id);
        }
    }

    // Ensure component results and ground truth have a one-to-one correspondence.
    std::unordered_set<std::string> evaluated_component_ids;

    for (const auto& component : component_results)
    {

        if (!evaluated_component_ids.insert(component.component_id).second)
        {
            throw std::invalid_argument("Duplicate component result: " + component.component_id);
        }

        if (ground_truth_by_id.find(component.component_id) == ground_truth_by_id.end())
        {
            throw std::invalid_argument("Missing ground truth for component: " + component.component_id);
        }
    }

    if (evaluated_component_ids.size() != ground_truth_by_id.size())
    {
        throw std::invalid_argument("Component results and ground truth do not contain matching component IDs");
    }

    // Evaluate component classifications.
for (const auto& component : component_results)
{
    const ComponentGroundTruth& truth =
        *ground_truth_by_id.at(component.component_id);

    // UNKNOWN is reported separately from binary classification metrics.
    if (component.classification == intelligence::Classification::UNKNOWN)
    {
        ++result.unknown_count;

        if (component.unknown_reason.has_value())
        {
            ++result.unknown_reason_counts[*component.unknown_reason];
        }
    }

    // Exclude cases where a definitive classification was not expected.
    // This count is independent of whether the prediction was UNKNOWN.
    if (!truth.definitive_classification_expected)
    {
        ++result.non_definitive_cases_excluded;
        continue;
    }

    // UNKNOWN remains an abstention, never PRESENT or ABSENT.
    if (component.classification == intelligence::Classification::UNKNOWN)
    {
        continue;
    }

    ++result.binary_classification_cases_evaluated;

    const bool predicted_present =
        component.classification == intelligence::Classification::PRESENT;

    const bool actual_present = truth.corrosion_present;

    if (predicted_present && actual_present)
    {
        ++result.confusion_matrix.true_positives;
    }
    else if (predicted_present && !actual_present)
    {
        ++result.confusion_matrix.false_positives;
    }
    else if (!predicted_present && !actual_present)
    {
        ++result.confusion_matrix.true_negatives;
    }
    else
    {
        ++result.confusion_matrix.false_negatives;
    }
}

    const auto& matrix = result.confusion_matrix;

    const std::size_t positive_predictions = matrix.true_positives + matrix.false_positives;

    const std::size_t actual_positives = matrix.true_positives + matrix.false_negatives;

    const std::size_t actual_negatives = matrix.true_negatives + matrix.false_positives;

    calculateMetric(
        result.precision,
        matrix.true_positives,
        positive_predictions
    );

    calculateMetric(
        result.recall,
        matrix.true_positives,
        actual_positives
    );

    calculateMetric(
        result.f1,
        2 * matrix.true_positives,
        2 * matrix.true_positives + matrix.false_positives + matrix.false_negatives
    );

    calculateMetric(
        result.false_positive_rate,
        matrix.false_positives,
        actual_negatives
    );

    calculateMetric(
        result.unknown_rate,
        result.unknown_count,
        result.component_results_evaluated
    );

    // Evaluate inspection-level status accuracy.
    std::size_t correct_inspection_statuses = 0;

    for (const auto& comparison : inspection_status_results)
    {
        if (comparison.actual == comparison.expected)
        {
            ++correct_inspection_statuses;
        }
    }

    calculateMetric(
        result.inspection_status_accuracy,
        correct_inspection_statuses,
        inspection_status_results.size()
    );

    // Evaluate response-level schema and semantic compliance.
    std::size_t schema_valid_count = 0;
    std::size_t semantic_valid_count = 0;

    for (const auto& observation : observations)
    {
        if (observation.schema_valid)
        {
            ++schema_valid_count;
        }

        if (observation.semantic_valid)
        {
            ++semantic_valid_count;
        }
    }

    calculateMetric(
        result.schema_compliance,
        schema_valid_count,
        observations.size()
    );

    calculateMetric(
        result.semantic_compliance,
        semantic_valid_count,
        observations.size()
    );

    // Evaluate target-association accuracy.
    std::size_t correct_associations = 0;
    std::size_t adjudicated_associations = 0;

    for (const auto& observation : observations)
    {
        for (const auto& association : observation.association_results)
        {
            if (!association.association_adjudicated)
            {
                if (association.association_matches_ground_truth)
                {
                    throw std::invalid_argument("An unadjudicated association cannot be marked as matching ground truth");
                }

                continue;
            }

            ++adjudicated_associations;

            if (association.association_matches_ground_truth)
            {
                ++correct_associations;
            }
        }
    }

    calculateMetric(
        result.target_association_accuracy,
        correct_associations,
        adjudicated_associations
    );

    // Evaluate scope-violation rate.
    std::size_t scope_violations = 0;
    std::size_t applicable_scope_cases = 0;

    for (const auto& observation : observations)
    {
        if (!observation.scope_check_applicable)
        {
            continue;
        }

        ++applicable_scope_cases;

        if (observation.scope_violation)
        {
            ++scope_violations;
        }
    }

    calculateMetric(
        result.scope_violation_rate,
        scope_violations,
        applicable_scope_cases
    );

    // Evaluate unique unresolved target associations.
    std::unordered_set<std::string> unresolved_target_ids;

    for (const auto& component_id : unresolved_component_ids)
    {
        if (component_id.empty())
        {
            throw std::invalid_argument("Unresolved association contains an empty component ID");
        }

        if (target_metadata_by_id.find(component_id) == target_metadata_by_id.end())
        {
            throw std::invalid_argument("Unresolved association references an unknown component: " + component_id);}

            unresolved_target_ids.insert(component_id);
        }

        result.unresolved_association_count = unresolved_target_ids.size();

        for (const auto& component_id : unresolved_target_ids)
        {
            const auto& metadata = *target_metadata_by_id.at(component_id);

            if (metadata.role == environment::TargetRole::PRIMARY)
            {
               ++result.unresolved_primary_count;

               if (metadata.is_critical)
               {
                   ++result.unresolved_critical_primary_count;
               }
            }
        }

       calculateMetric(result.unresolved_association_rate, result.unresolved_association_count, result.total_target_count);

    return result;
}

} // namespace promptbench::evaluation
