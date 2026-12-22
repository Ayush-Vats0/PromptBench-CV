#include "integration/evaluation_facade.hpp"

#include "evaluation/evaluation_engine.hpp"

#include <nlohmann/json.hpp>

#include <initializer_list>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace promptbench::integration {
namespace {

using Json = nlohmann::json;

using promptbench::environment::InspectionStatus;
using promptbench::environment::TargetRole;
using promptbench::evaluation::AssociationEvaluation;
using promptbench::evaluation::ComponentGroundTruth;
using promptbench::evaluation::EvaluationObservation;
using promptbench::evaluation::EvaluationResult;
using promptbench::evaluation::InspectionStatusComparison;
using promptbench::evaluation::TargetEvaluationMetadata;
using promptbench::intelligence::Classification;
using promptbench::intelligence::ComponentClassification;
using promptbench::intelligence::UnknownReason;


// -----------------------------------------------------------------------------
// JSON validation helpers
// -----------------------------------------------------------------------------

void requireObject(const Json& value, const std::string& field)
{
    if (!value.is_object()) {
        throw std::invalid_argument(
            field + " must be an object."
        );
    }
}


void requireArray(const Json& value, const std::string& field)
{
    if (!value.is_array()) {
        throw std::invalid_argument(
            field + " must be an array."
        );
    }
}


void requireExactKeys(
    const Json& value,
    std::initializer_list<const char*> expected,
    const std::string& field
)
{
    requireObject(value, field);

    std::set<std::string> expected_keys;

    for (const char* key : expected) {
        expected_keys.insert(key);
    }

    std::set<std::string> actual_keys;

    for (auto it = value.begin(); it != value.end(); ++it) {
        actual_keys.insert(it.key());
    }

    if (actual_keys != expected_keys) {
        throw std::invalid_argument(
            field + " contains missing or unexpected fields."
        );
    }
}


std::string requireString(
    const Json& object,
    const std::string& key,
    const std::string& field
)
{
    const auto it = object.find(key);

    if (it == object.end() || !it->is_string()) {
        throw std::invalid_argument(
            field + "." + key + " must be a string."
        );
    }

    const std::string value = it->get<std::string>();

    if (value.empty()) {
        throw std::invalid_argument(
            field + "." + key + " must not be empty."
        );
    }

    return value;
}


bool requireBool(
    const Json& object,
    const std::string& key,
    const std::string& field
)
{
    const auto it = object.find(key);

    if (it == object.end() || !it->is_boolean()) {
        throw std::invalid_argument(
            field + "." + key + " must be a boolean."
        );
    }

    return it->get<bool>();
}


std::vector<std::string> parseStringArray(
    const Json& value,
    const std::string& field,
    bool require_unique = true
)
{
    requireArray(value, field);

    std::vector<std::string> result;
    std::unordered_set<std::string> unique_values;

    for (const auto& item : value) {
        if (!item.is_string()) {
            throw std::invalid_argument(
                field + " must contain only strings."
            );
        }

        const std::string parsed = item.get<std::string>();

        if (parsed.empty()) {
            throw std::invalid_argument(
                field + " must not contain empty strings."
            );
        }

        if (require_unique && !unique_values.insert(parsed).second) {
            throw std::invalid_argument(
                field + " contains duplicate values."
            );
        }

        result.push_back(parsed);
    }

    return result;
}


// -----------------------------------------------------------------------------
// Enum parsing
// -----------------------------------------------------------------------------

Classification parseClassification(const std::string& value)
{
    if (value == "PRESENT") return Classification::PRESENT;
    if (value == "ABSENT") return Classification::ABSENT;
    if (value == "UNKNOWN") return Classification::UNKNOWN;

    throw std::invalid_argument(
        "Invalid classification: " + value
    );
}


UnknownReason parseUnknownReason(const std::string& value)
{
    if (value == "INSUFFICIENT_VISIBILITY")
        return UnknownReason::INSUFFICIENT_VISIBILITY;

    if (value == "INSUFFICIENT_COVERAGE")
        return UnknownReason::INSUFFICIENT_COVERAGE;

    if (value == "CAPABILITY_UNVERIFIED")
        return UnknownReason::CAPABILITY_UNVERIFIED;

    if (value == "ASSOCIATION_UNRESOLVED")
        return UnknownReason::ASSOCIATION_UNRESOLVED;

    if (value == "INSUFFICIENT_EVIDENCE")
        return UnknownReason::INSUFFICIENT_EVIDENCE;

    if (value == "OTHER")
        return UnknownReason::OTHER;

    throw std::invalid_argument(
        "Invalid unknown reason: " + value
    );
}


TargetRole parseTargetRole(const std::string& value)
{
    if (value == "PRIMARY") return TargetRole::PRIMARY;
    if (value == "SUPPLEMENTARY") return TargetRole::SUPPLEMENTARY;

    throw std::invalid_argument(
        "Invalid target role: " + value
    );
}


InspectionStatus parseInspectionStatus(const std::string& value)
{
    if (value == "ACCEPTED") return InspectionStatus::ACCEPTED;

    if (value == "ACCEPTED_WITH_EXCEPTIONS")
        return InspectionStatus::ACCEPTED_WITH_EXCEPTIONS;

    if (value == "REVIEW_REQUIRED")
        return InspectionStatus::REVIEW_REQUIRED;

    throw std::invalid_argument(
        "Invalid inspection status: " + value
    );
}


// -----------------------------------------------------------------------------
// Enum serialization
// -----------------------------------------------------------------------------

std::string toString(Classification value)
{
    switch (value) {
        case Classification::PRESENT: return "PRESENT";
        case Classification::ABSENT: return "ABSENT";
        case Classification::UNKNOWN: return "UNKNOWN";
    }

    throw std::invalid_argument("Invalid Classification value.");
}


std::string toString(UnknownReason value)
{
    switch (value) {
        case UnknownReason::INSUFFICIENT_VISIBILITY:
            return "INSUFFICIENT_VISIBILITY";

        case UnknownReason::INSUFFICIENT_COVERAGE:
            return "INSUFFICIENT_COVERAGE";

        case UnknownReason::CAPABILITY_UNVERIFIED:
            return "CAPABILITY_UNVERIFIED";

        case UnknownReason::ASSOCIATION_UNRESOLVED:
            return "ASSOCIATION_UNRESOLVED";

        case UnknownReason::INSUFFICIENT_EVIDENCE:
            return "INSUFFICIENT_EVIDENCE";

        case UnknownReason::OTHER:
            return "OTHER";
    }

    throw std::invalid_argument("Invalid UnknownReason value.");
}


// -----------------------------------------------------------------------------
// Evaluation input structures
// -----------------------------------------------------------------------------

struct ParsedEvaluationCase
{
    std::string case_id;

    std::vector<ComponentClassification> component_results;

    std::vector<ComponentGroundTruth> ground_truth;

    std::vector<TargetEvaluationMetadata> target_metadata;

    std::vector<std::string> unresolved_component_ids;

    std::vector<InspectionStatusComparison> inspection_status_results;

    std::vector<EvaluationObservation> observations;
};


ParsedEvaluationCase parseEvaluationCase(const Json& data)
{
    requireExactKeys(
        data,
        {
            "case_id",
            "component_results",
            "ground_truth",
            "target_metadata",
            "unresolved_component_ids",
            "inspection_status_comparison",
            "observations"
        },
        "evaluation case"
    );

    ParsedEvaluationCase result;

    result.case_id = requireString(
        data,
        "case_id",
        "evaluation case"
    );

    // Component classifications.

    const Json& components = data["component_results"];

    requireArray(components, "component_results");

    for (const auto& item : components) {
        requireExactKeys(
            item,
            {
                "inspection_id",
                "component_id",
                "classification",
                "unknown_reason",
                "supporting_evidence_ids"
            },
            "component result"
        );

        ComponentClassification component;

        component.inspection_id = requireString(
            item,
            "inspection_id",
            "component result"
        );

        component.component_id = requireString(
            item,
            "component_id",
            "component result"
        );

        component.classification = parseClassification(
            requireString(
                item,
                "classification",
                "component result"
            )
        );

        const Json& reason = item["unknown_reason"];

        if (reason.is_null()) {
            component.unknown_reason = std::nullopt;
        } else if (reason.is_string()) {
            component.unknown_reason = parseUnknownReason(
                reason.get<std::string>()
            );
        } else {
            throw std::invalid_argument(
                "component result.unknown_reason must be a string or null."
            );
        }

        component.supporting_evidence_ids = parseStringArray(
            item["supporting_evidence_ids"],
            "component result.supporting_evidence_ids"
        );

        result.component_results.push_back(
            std::move(component)
        );
    }

    // Evaluator-only ground truth.

    const Json& truths = data["ground_truth"];

    requireArray(truths, "ground_truth");

    for (const auto& item : truths) {
        requireExactKeys(
            item,
            {
                "component_id",
                "corrosion_present",
                "definitive_classification_expected"
            },
            "ground truth"
        );

        result.ground_truth.push_back(
            ComponentGroundTruth{
                requireString(item, "component_id", "ground truth"),
                requireBool(item, "corrosion_present", "ground truth"),
                requireBool(
                    item,
                    "definitive_classification_expected",
                    "ground truth"
                )
            }
        );
    }

    // Target metadata.

    const Json& targets = data["target_metadata"];

    requireArray(targets, "target_metadata");

    for (const auto& item : targets) {
        requireExactKeys(
            item,
            {
                "component_id",
                "role",
                "is_critical"
            },
            "target metadata"
        );

        result.target_metadata.push_back(
            TargetEvaluationMetadata{
                requireString(item, "component_id", "target metadata"),
                parseTargetRole(
                    requireString(item, "role", "target metadata")
                ),
                requireBool(item, "is_critical", "target metadata")
            }
        );
    }

    // Unresolved association candidate targets.

    result.unresolved_component_ids = parseStringArray(
    data["unresolved_component_ids"],
    "unresolved_component_ids",
    false
    );

    // Optional inspection status comparison.

    const Json& status = data["inspection_status_comparison"];

    if (!status.is_null()) {
        requireExactKeys(
            status,
            {
                "actual",
                "expected"
            },
            "inspection_status_comparison"
        );

        result.inspection_status_results.push_back(
            InspectionStatusComparison{
                parseInspectionStatus(
                    requireString(
                        status,
                        "actual",
                        "inspection_status_comparison"
                    )
                ),
                parseInspectionStatus(
                    requireString(
                        status,
                        "expected",
                        "inspection_status_comparison"
                    )
                )
            }
        );
    }

    // Evaluation observations.

    const Json& observations = data["observations"];

    requireArray(observations, "observations");

    for (const auto& item : observations) {
        requireExactKeys(
            item,
            {
                "schema_valid",
                "semantic_valid",
                "scope_check_applicable",
                "scope_violation",
                "association_results"
            },
            "evaluation observation"
        );

        EvaluationObservation observation;

        observation.schema_valid = requireBool(
            item,
            "schema_valid",
            "evaluation observation"
        );

        observation.semantic_valid = requireBool(
            item,
            "semantic_valid",
            "evaluation observation"
        );

        observation.scope_check_applicable = requireBool(
            item,
            "scope_check_applicable",
            "evaluation observation"
        );

        observation.scope_violation = requireBool(
            item,
            "scope_violation",
            "evaluation observation"
        );

        const Json& associations = item["association_results"];

        requireArray(associations, "association_results");

        for (const auto& association : associations) {
            requireExactKeys(
                association,
                {
                    "finding_id",
                    "association_adjudicated",
                    "association_matches_ground_truth"
                },
                "association result"
            );

            observation.association_results.push_back(
                AssociationEvaluation{
                    requireString(
                        association,
                        "finding_id",
                        "association result"
                    ),
                    requireBool(
                        association,
                        "association_adjudicated",
                        "association result"
                    ),
                    requireBool(
                        association,
                        "association_matches_ground_truth",
                        "association result"
                    )
                }
            );
        }

        result.observations.push_back(
            std::move(observation)
        );
    }

    return result;
}


// -----------------------------------------------------------------------------
// Metric serialization
// -----------------------------------------------------------------------------

Json serializeMetric(
    const promptbench::evaluation::MetricValue& metric
)
{
    Json value = nullptr;

    if (metric.value.has_value()) {
        value = *metric.value;
    }

    return {
        {"numerator", metric.numerator},
        {"denominator", metric.denominator},
        {"value", std::move(value)}
    };
}


Json serializeEvaluationResult(const EvaluationResult& result)
{
    Json unknown_reasons = Json::object();

    for (const auto& entry : result.unknown_reason_counts) {
        unknown_reasons[toString(entry.first)] = entry.second;
    }

    return {
        {"component_results_evaluated",
         result.component_results_evaluated},

        {"total_target_count",
         result.total_target_count},

        {"primary_target_count",
         result.primary_target_count},

        {"critical_primary_target_count",
         result.critical_primary_target_count},

        {"unresolved_association_count",
         result.unresolved_association_count},

        {"unresolved_primary_count",
         result.unresolved_primary_count},

        {"unresolved_critical_primary_count",
         result.unresolved_critical_primary_count},

        {"binary_classification_cases_evaluated",
         result.binary_classification_cases_evaluated},

        {"non_definitive_cases_excluded",
         result.non_definitive_cases_excluded},

        {"unknown_count",
         result.unknown_count},

        {"unknown_reason_counts",
         std::move(unknown_reasons)},

        {"confusion_matrix", {
            {"true_positives",
             result.confusion_matrix.true_positives},

            {"false_positives",
             result.confusion_matrix.false_positives},

            {"true_negatives",
             result.confusion_matrix.true_negatives},

            {"false_negatives",
             result.confusion_matrix.false_negatives}
        }},

        {"precision", serializeMetric(result.precision)},
        {"recall", serializeMetric(result.recall)},
        {"f1", serializeMetric(result.f1)},
        {"false_positive_rate",
         serializeMetric(result.false_positive_rate)},
        {"unknown_rate", serializeMetric(result.unknown_rate)},
        {"schema_compliance",
         serializeMetric(result.schema_compliance)},
        {"semantic_compliance",
         serializeMetric(result.semantic_compliance)},
        {"target_association_accuracy",
         serializeMetric(result.target_association_accuracy)},
        {"scope_violation_rate",
         serializeMetric(result.scope_violation_rate)},
        {"unresolved_association_rate",
         serializeMetric(result.unresolved_association_rate)},
        {"inspection_status_accuracy",
         serializeMetric(result.inspection_status_accuracy)}
    };
}


// -----------------------------------------------------------------------------
// Aggregate identity qualification
// -----------------------------------------------------------------------------

std::string qualifyId(
    const std::string& case_id,
    const std::string& component_id
)
{
    return case_id + "::" + component_id;
}


void appendToAggregate(
    const ParsedEvaluationCase& source,
    ParsedEvaluationCase& aggregate
)
{
    for (auto component : source.component_results) {
        component.component_id = qualifyId(
            source.case_id,
            component.component_id
        );

        aggregate.component_results.push_back(
            std::move(component)
        );
    }

    for (auto truth : source.ground_truth) {
        truth.component_id = qualifyId(
            source.case_id,
            truth.component_id
        );

        aggregate.ground_truth.push_back(
            std::move(truth)
        );
    }

    for (auto metadata : source.target_metadata) {
        metadata.component_id = qualifyId(
            source.case_id,
            metadata.component_id
        );

        aggregate.target_metadata.push_back(
            std::move(metadata)
        );
    }

    for (const auto& component_id : source.unresolved_component_ids) {
        aggregate.unresolved_component_ids.push_back(
            qualifyId(source.case_id, component_id)
        );
    }

    aggregate.inspection_status_results.insert(
        aggregate.inspection_status_results.end(),
        source.inspection_status_results.begin(),
        source.inspection_status_results.end()
    );

    for (auto observation : source.observations) {
        for (auto& association : observation.association_results) {
            association.finding_id = qualifyId(
                source.case_id,
                association.finding_id
            );
        }

        aggregate.observations.push_back(
            std::move(observation)
        );
    }
}

} // namespace


// -----------------------------------------------------------------------------
// Public façade operation
// -----------------------------------------------------------------------------

std::string EvaluationFacade::evaluateBatch(
    const std::string& evaluation_json
) const
{
    if (evaluation_json.empty()) {
        throw std::invalid_argument(
            "Evaluation JSON must not be empty."
        );
    }

    Json document;

    try {
        document = Json::parse(evaluation_json);
    }
    catch (const Json::parse_error& error) {
        throw std::invalid_argument(
            std::string("Invalid evaluation JSON: ") + error.what()
        );
    }

    requireExactKeys(
        document,
        {"cases"},
        "evaluation batch"
    );

    const Json& cases = document["cases"];

    requireArray(cases, "cases");

    if (cases.empty()) {
        throw std::invalid_argument(
            "Evaluation batch must contain at least one case."
        );
    }

    promptbench::evaluation::EvaluationEngine engine;

    ParsedEvaluationCase aggregate;
    aggregate.case_id = "AGGREGATE";

    Json case_results = Json::object();

    std::unordered_set<std::string> case_ids;

    for (const auto& case_json : cases) {
        ParsedEvaluationCase parsed = parseEvaluationCase(case_json);

        if (!case_ids.insert(parsed.case_id).second) {
            throw std::invalid_argument(
                "Duplicate evaluation case ID: " + parsed.case_id
            );
        }

        const EvaluationResult case_result = engine.evaluate(
            parsed.component_results,
            parsed.ground_truth,
            parsed.target_metadata,
            parsed.unresolved_component_ids,
            parsed.inspection_status_results,
            parsed.observations
        );

        case_results[parsed.case_id] =
            serializeEvaluationResult(case_result);

        appendToAggregate(parsed, aggregate);
    }

    const EvaluationResult aggregate_result = engine.evaluate(
        aggregate.component_results,
        aggregate.ground_truth,
        aggregate.target_metadata,
        aggregate.unresolved_component_ids,
        aggregate.inspection_status_results,
        aggregate.observations
    );

    Json response = {
        {"case_results", std::move(case_results)},
        {"aggregate_result",
         serializeEvaluationResult(aggregate_result)}
    };

    return response.dump();
}

} // namespace promptbench::integration

