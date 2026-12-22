#include "evaluation/evaluation_engine.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <optional>

using namespace promptbench;

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

intelligence::ComponentClassification makeClassification(
    const std::string& component_id,
    intelligence::Classification classification,
    std::optional<intelligence::UnknownReason> reason = std::nullopt
)
{
    return intelligence::ComponentClassification
    {
        "inspection-001",
        component_id,
        classification,
        reason,
        {}
    };
}

evaluation::ComponentGroundTruth makeGroundTruth(
    const std::string& component_id,
    bool corrosion_present,
    bool definitive_expected = true
)
{
    return evaluation::ComponentGroundTruth
    {
        component_id,
        corrosion_present,
        definitive_expected
    };
}

std::vector<evaluation::TargetEvaluationMetadata> makeDefaultTargetMetadata(const std::vector<intelligence::ComponentClassification>& results)
{
    std::vector<evaluation::TargetEvaluationMetadata> metadata;

    for (const auto& component : results)
    {
        metadata.push_back(
            {
                component.component_id,
                environment::TargetRole::PRIMARY,
                false
            }
        );
    }

    return metadata;
}

evaluation::EvaluationObservation makeObservation(
    bool schema_valid,
    bool semantic_valid
)
{
    evaluation::EvaluationObservation observation;

    observation.schema_valid = schema_valid;
    observation.semantic_valid = semantic_valid;

    return observation;
}

void testBinaryClassificationMetrics()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification>
    results{
        makeClassification("C1", intelligence::Classification::PRESENT),
        makeClassification("C2", intelligence::Classification::ABSENT),
        makeClassification("C3", intelligence::Classification::PRESENT),
        makeClassification("C4", intelligence::Classification::ABSENT)
    };

    const std::vector<evaluation::ComponentGroundTruth>
    truth{
        makeGroundTruth("C1", true),
        makeGroundTruth("C2", false),
        makeGroundTruth("C3", false),
        makeGroundTruth("C4", true)
    };

    const auto result = engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, {}, {});

    require(result.component_results_evaluated == 4, "Expected four component results evaluated");

    require(result.binary_classification_cases_evaluated == 4, "Expected four binary-eligible cases evaluated");

    require(result.non_definitive_cases_excluded == 0, "Expected no non-definitive cases excluded");

    require(result.confusion_matrix.true_positives == 1, "Expected one true positive");

    require(result.confusion_matrix.true_negatives == 1, "Expected one true negative");

    require(result.confusion_matrix.false_positives == 1, "Expected one false positive");

    require(result.confusion_matrix.false_negatives == 1, "Expected one false negative");

    require(result.precision.value.has_value(), "Precision should be available");

    require(std::abs(*result.precision.value - 0.5) < 1e-9, "Precision should equal 0.5");

    require(std::abs(*result.recall.value - 0.5) < 1e-9, "Recall should equal 0.5");

    require(std::abs(*result.f1.value - 0.5) < 1e-9, "F1 should equal 0.5");

    require(std::abs(*result.false_positive_rate.value - 0.5) < 1e-9, "False-positive rate should equal 0.5");
}

void testUnknownClassificationReportedSeparately()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification("C1", intelligence::Classification::PRESENT),
        makeClassification(
            "C2",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::INSUFFICIENT_VISIBILITY
        )
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", true),
        makeGroundTruth("C2", true)
    };

    const auto result = engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, {}, {});

    require(result.unknown_count == 1, "Expected one UNKNOWN classification");

    require(result.unknown_reason_counts.at(intelligence::UnknownReason::INSUFFICIENT_VISIBILITY) == 1, "Expected one insufficient-visibility reason");

    require(result.confusion_matrix.true_positives == 1, "Expected one true positive");

    require(result.confusion_matrix.false_negatives == 0, "UNKNOWN must not be counted as a false negative");

    require(std::abs(*result.unknown_rate.value - 0.5) < 1e-9, "UNKNOWN rate should equal 0.5");
}

void testNonDefinitiveGroundTruthExcludedFromBinaryMetrics()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification>
    results{
        makeClassification("C1", intelligence::Classification::PRESENT),
        makeClassification("C2", intelligence::Classification::ABSENT),
        makeClassification(
            "C3",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::INSUFFICIENT_VISIBILITY
        )
    };

    const std::vector<evaluation::ComponentGroundTruth>
    truth{
        makeGroundTruth("C1", true, true),
        makeGroundTruth("C2", true, false),
        makeGroundTruth("C3", false, false)
    };

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        {}
    );

    require(
        result.component_results_evaluated == 3,
        "Expected three component results evaluated"
    );

    require(
        result.binary_classification_cases_evaluated == 1,
        "Expected one binary-eligible case evaluated"
    );

    require(
        result.non_definitive_cases_excluded == 2,
        "Expected two non-definitive cases excluded, including UNKNOWN"
    );

    require(
        result.unknown_count == 1,
        "Expected one UNKNOWN classification"
    );

    require(
        result.confusion_matrix.true_positives == 1,
        "Expected one true positive"
    );

    require(
        result.confusion_matrix.false_negatives == 0 &&
        result.confusion_matrix.false_positives == 0 &&
        result.confusion_matrix.true_negatives == 0,
        "Non-definitive cases must not enter the binary confusion matrix"
    );
}

void testZeroDenominatorsProduceNATrue()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification>
    results{
        makeClassification("C1", intelligence::Classification::ABSENT)
    };

    const std::vector<evaluation::ComponentGroundTruth>
    truth{
        makeGroundTruth("C1", false)
    };

    const auto result = engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, {}, {});

    require(!result.precision.value.has_value(), "Precision should be N/A when no positive predictions exist");

    require(!result.recall.value.has_value(), "Recall should be N/A when no actual positives exist");

    require(result.false_positive_rate.value.has_value(), "False-positive rate should be available");

    require(std::abs(*result.false_positive_rate.value) < 1e-9, "False-positive rate should equal zero");

    require(!result.f1.value.has_value(), "F1 should be N/A when its denominator is zero");

    require(!result.inspection_status_accuracy.value.has_value(), "Inspection-status accuracy should be N/A without comparisons");
}

void testInspectionStatusAccuracy()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification>
    results{
        makeClassification("C1", intelligence::Classification::PRESENT)
    };

    const std::vector<evaluation::ComponentGroundTruth>
    truth{
        makeGroundTruth("C1", true)
    };

    const std::vector<evaluation::InspectionStatusComparison>
    comparisons{
        {
            environment::InspectionStatus::ACCEPTED,
            environment::InspectionStatus::ACCEPTED
        },
        {
            environment::InspectionStatus::REVIEW_REQUIRED,
            environment::InspectionStatus::ACCEPTED
        }
    };

    const auto result = engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, comparisons, {});

    require(std::abs(*result.inspection_status_accuracy.value - 0.5) < 1e-9, "Inspection-status accuracy should equal 0.5");
}

void testUnknownPreservedUnderAcceptedWithExceptions()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification(
            "C1",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        ),
        makeClassification(
            "C2",
            intelligence::Classification::ABSENT
        )
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", true, false),
        makeGroundTruth("C2", false, true)
    };

    const std::vector<evaluation::InspectionStatusComparison>
    inspection_status_results
    {
        {
            environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS,
            environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS
        }
    };

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {"C1"},
        inspection_status_results,
        {}
    );

    require(result.unknown_count == 1, "UNKNOWN classification must remain preserved");

    require(result.unknown_reason_counts.at(intelligence::UnknownReason::ASSOCIATION_UNRESOLVED) == 1, "Association-unresolved reason must remain recorded");

    require(result.unknown_rate.numerator == 1 && result.unknown_rate.denominator == 2, "UNKNOWN rate must remain 1/2");

    require(result.inspection_status_accuracy.numerator == 1 && result.inspection_status_accuracy.denominator == 1, "Inspection status must be evaluated independently"
    );

    require(result.confusion_matrix.true_negatives == 1, "The definitive ABSENT result must remain correctly evaluated");
}

void testMismatchedAndDuplicateGroundTruthRejected()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification>
    results{makeClassification("C1", intelligence::Classification::PRESENT)};

    bool missing_ground_truth_rejected = false;

    try
     {
        const std::vector<evaluation::ComponentGroundTruth>
        truth{
            makeGroundTruth("C2", true)
        };

        engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        missing_ground_truth_rejected = true;
    }

    require(missing_ground_truth_rejected, "Mismatched component IDs must be rejected");

    bool duplicate_ground_truth_rejected = false;

    try
     {
        const std::vector<evaluation::ComponentGroundTruth>
        truth{
            makeGroundTruth("C1", true),
            makeGroundTruth("C1", false)
        };

        engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        duplicate_ground_truth_rejected = true;
    }

    require(duplicate_ground_truth_rejected, "Duplicate ground-truth component IDs must be rejected");
}

void testSchemaAndSemanticCompliance()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results;
    const std::vector<evaluation::ComponentGroundTruth> truth;

    const std::vector<evaluation::EvaluationObservation> observations
    {
        makeObservation(true, true),
        makeObservation(true, false),
        makeObservation(false, true),
        makeObservation(false, false)
    };

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        observations
    );

    require(result.schema_compliance.numerator == 2, "Expected two schema-valid responses");

    require(result.schema_compliance.denominator == 4, "Expected four schema responses evaluated");

    require(std::abs(*result.schema_compliance.value - 0.5) < 1e-9, "Schema compliance should equal 0.5");

    require(result.semantic_compliance.numerator == 2, "Expected two semantically valid responses");

    require(result.semantic_compliance.denominator == 4, "Expected four semantic responses evaluated");

    require(std::abs(*result.semantic_compliance.value - 0.5) < 1e-9, "Semantic compliance should equal 0.5");
}

void testTargetAssociationAccuracy()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results;
    const std::vector<evaluation::ComponentGroundTruth> truth;

    auto observation = makeObservation(true, true);

    observation.association_results =
    {
        {"F1", true, true},
        {"F2", true, false},
        {"F3", false, false}
    };

    const std::vector<evaluation::EvaluationObservation> observations
    {
        observation
    };

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        observations
    );

    require(result.target_association_accuracy.numerator == 1, "Expected one correct adjudicated association");

    require(result.target_association_accuracy.denominator == 2, "Expected two adjudicated associations");

    require(std::abs(*result.target_association_accuracy.value - 0.5) < 1e-9, "Target-association accuracy should equal 0.5");
}

void testScopeViolationRate()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results;
    const std::vector<evaluation::ComponentGroundTruth> truth;

    auto first = makeObservation(true, true);
    first.scope_check_applicable = true;
    first.scope_violation = false;

    auto second = makeObservation(true, true);
    second.scope_check_applicable = true;
    second.scope_violation = true;

    auto third = makeObservation(true, true);
    third.scope_check_applicable = false;
    third.scope_violation = false;

    const std::vector<evaluation::EvaluationObservation> observations
    {
        first,
        second,
        third
    };

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        observations
    );

    require(result.scope_violation_rate.numerator == 1, "Expected one scope violation");

    require(result.scope_violation_rate.denominator == 2, "Expected two applicable scope cases");

    require(std::abs(*result.scope_violation_rate.value - 0.5) < 1e-9, "Scope-violation rate should equal 0.5");
}

void testUnresolvedAssociationRate()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification(
            "C1",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        ),
        makeClassification(
            "C2",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::INSUFFICIENT_VISIBILITY
        ),
        makeClassification(
            "C3",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        ),
        makeClassification(
            "C4",
            intelligence::Classification::ABSENT
        )
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", true),
        makeGroundTruth("C2", true),
        makeGroundTruth("C3", false),
        makeGroundTruth("C4", false)
    };

    const auto result = engine.evaluate(results, truth, makeDefaultTargetMetadata(results), {"C1", "C3"}, {}, {});

    require(result.unresolved_association_rate.numerator == 2, "Expected two unresolved component associations");

    require(result.unresolved_association_rate.denominator == 4, "Expected four targets in scope");

    require(std::abs(*result.unresolved_association_rate.value - 0.5) < 1e-9,"Unresolved-association rate should equal 0.5");
}


void testTargetRoleAndUnresolvedAssociationBreakdown()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification(
            "C1",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        ),
        makeClassification(
            "C2",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        ),
        makeClassification(
            "C3",
            intelligence::Classification::PRESENT
        ),
        makeClassification(
            "C4",
            intelligence::Classification::UNKNOWN,
            intelligence::UnknownReason::ASSOCIATION_UNRESOLVED
        )
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", true, false),
        makeGroundTruth("C2", true, false),
        makeGroundTruth("C3", true, true),
        makeGroundTruth("C4", false, false)
    };

    const std::vector<evaluation::TargetEvaluationMetadata> metadata
    {
        {"C1", environment::TargetRole::PRIMARY, true},
        {"C2", environment::TargetRole::PRIMARY, false},
        {"C3", environment::TargetRole::PRIMARY, true},
        {"C4", environment::TargetRole::SUPPLEMENTARY, false}
    };

     const std::vector<std::string> unresolved_component_ids
     {
         "C1", "C2", "C4"
     };

    const auto result = engine.evaluate(
        results,
        truth,
        metadata,
        unresolved_component_ids,
        {},
        {}
    );

    require(result.total_target_count == 4, "Expected four total targets");

    require(result.primary_target_count == 3, "Expected three primary targets");

    require(result.critical_primary_target_count == 2, "Expected two critical primary targets");

    require(result.unresolved_association_count == 3, "Expected three unresolved associations");

    require(result.unresolved_primary_count == 2, "Expected two unresolved primary associations");

    require(result.unresolved_critical_primary_count == 1, "Expected one unresolved critical-primary association");

    require(result.unresolved_association_rate.numerator == 3 && result.unresolved_association_rate.denominator == 4, "Expected unresolved-association rate of 3/4");

    require(std::abs(*result.unresolved_association_rate.value - 0.75) < 1e-9, "Unresolved-association rate should equal 0.75");
}


void testInvalidTargetMetadataRejected()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification("C1", intelligence::Classification::PRESENT)
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", true)
    };

    // Case 1: Empty component ID.
    bool empty_id_rejected = false;

    try
    {
        const std::vector<evaluation::TargetEvaluationMetadata> metadata
        {
            {"", environment::TargetRole::PRIMARY, false}
        };

        engine.evaluate(results, truth, metadata, {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        empty_id_rejected = true;
    }

    require(empty_id_rejected, "Empty metadata component ID must be rejected");

    // Case 2: Invalid target role.
    bool invalid_role_rejected = false;

    try
    {
        const std::vector<evaluation::TargetEvaluationMetadata> metadata
        {
            {
                "C1",
                static_cast<environment::TargetRole>(99),
                false
            }
        };

        engine.evaluate(results, truth, metadata, {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        invalid_role_rejected = true;
    }

    require(invalid_role_rejected, "Invalid target role must be rejected");

    // Case 3: Duplicate metadata component ID.
    bool duplicate_id_rejected = false;

    try
    {
        const std::vector<evaluation::TargetEvaluationMetadata> metadata
        {
            {"C1", environment::TargetRole::PRIMARY, false},
            {"C1", environment::TargetRole::SUPPLEMENTARY, false}
        };

        engine.evaluate(results, truth, metadata, {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        duplicate_id_rejected = true;
    }

    require(duplicate_id_rejected, "Duplicate metadata component ID must be rejected");

    // Case 4: Missing metadata.
    bool missing_metadata_rejected = false;

    try
    {
        const std::vector<evaluation::TargetEvaluationMetadata> metadata;

        engine.evaluate(results, truth, metadata, {}, {}, {});
    }
    catch (const std::invalid_argument&)
    {
        missing_metadata_rejected = true;
    }

    require(missing_metadata_rejected, "Missing target metadata must be rejected");
}

void testAdditionalMetricsHandleZeroDenominators()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results;
    const std::vector<evaluation::ComponentGroundTruth> truth;
    const std::vector<evaluation::EvaluationObservation> observations;

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        observations
    );

    require(!result.schema_compliance.value.has_value(), "Schema compliance should be N/A");

    require(!result.semantic_compliance.value.has_value(), "Semantic compliance should be N/A");

    require(!result.target_association_accuracy.value.has_value(), "Association accuracy should be N/A");

    require(!result.scope_violation_rate.value.has_value(), "Scope-violation rate should be N/A");

    require(!result.unresolved_association_rate.value.has_value(), "Unresolved-association rate should be N/A");

    require(
    result.total_target_count == 0 &&
    result.primary_target_count == 0 &&
    result.critical_primary_target_count == 0,
    "Target population counts should be zero");

    require(
    result.unresolved_association_count == 0 &&
    result.unresolved_primary_count == 0 &&
    result.unresolved_critical_primary_count == 0,
    "Unresolved-association counts should be zero");

    require(
    result.unresolved_association_rate.numerator == 0 &&
    result.unresolved_association_rate.denominator == 0,
    "Unresolved-association rate should have a zero numerator and denominator");
}

void testUnadjudicatedAssociationCannotBeMarkedCorrect()
{
    evaluation::EvaluationEngine engine;

    auto observation = makeObservation(true, true);
    observation.association_results =
    {
        {"F1", false, true}
    };

    bool rejected = false;

    try
    {
        const std::vector<intelligence::ComponentClassification> results;
        const std::vector<evaluation::ComponentGroundTruth> truth;

        engine.evaluate(
            results,
            truth,
            makeDefaultTargetMetadata(results),
            {},
            {},
            {observation}
        );
    }
    catch (const std::invalid_argument&)
    {
        rejected = true;
    }

    require(rejected, "An unadjudicated association marked correct must be rejected");
}

void testNonApplicableScopeChecksExcluded()
{
    evaluation::EvaluationEngine engine;

    auto observation = makeObservation(true, true);
    observation.scope_check_applicable = false;
    observation.scope_violation = true;

    const std::vector<intelligence::ComponentClassification> results;
    const std::vector<evaluation::ComponentGroundTruth> truth;

    const auto result = engine.evaluate(
        results,
        truth,
        makeDefaultTargetMetadata(results),
        {},
        {},
        {observation}
    );

    require(result.scope_violation_rate.numerator == 0, "Non-applicable scope violation must not be counted");

    require(result.scope_violation_rate.denominator == 0, "Non-applicable scope check must not enter denominator");

    require(!result.scope_violation_rate.value.has_value(), "Scope-violation rate should be N/A");
}

void testUnresolvedNonCorrosionAssociationIsReported()
{
    evaluation::EvaluationEngine engine;

    const std::vector<intelligence::ComponentClassification> results
    {
        makeClassification("C1", intelligence::Classification::ABSENT)
    };

    const std::vector<evaluation::ComponentGroundTruth> truth
    {
        makeGroundTruth("C1", false)
    };

    const std::vector<evaluation::TargetEvaluationMetadata> metadata
    {
        {"C1", environment::TargetRole::SUPPLEMENTARY, false}
    };

    // The unresolved association comes from a non-corrosion
    // detection, so the component classification remains ABSENT.
    const std::vector<std::string> unresolved_component_ids
    {
        "C1",
        "C1"
    };

    const auto result = engine.evaluate(
        results,
        truth,
        metadata,
        unresolved_component_ids,
        {},
        {}
    );

    require(result.unresolved_association_count == 1, "Duplicate unresolved detections must count once");

    require(result.unresolved_primary_count == 0, "Supplementary unresolved target must not count as primary");

    require(result.unresolved_critical_primary_count == 0, "Supplementary unresolved target must not count as critical primary");

    require(result.unresolved_association_rate.numerator == 1 && result.unresolved_association_rate.denominator == 1, "Expected unresolved-association rate of 1/1");

    require(result.confusion_matrix.true_negatives == 1, "Non-corrosion unresolved association must not alter component classification");
}

} // namespace

int main()
{
    try {
        testBinaryClassificationMetrics();
        testUnknownClassificationReportedSeparately();
        testNonDefinitiveGroundTruthExcludedFromBinaryMetrics();
        testZeroDenominatorsProduceNATrue();
        testInspectionStatusAccuracy();
        testMismatchedAndDuplicateGroundTruthRejected();
        testUnknownPreservedUnderAcceptedWithExceptions();
        testSchemaAndSemanticCompliance();
        testTargetAssociationAccuracy();
        testScopeViolationRate();
        testTargetRoleAndUnresolvedAssociationBreakdown();
        testInvalidTargetMetadataRejected();
        testUnresolvedAssociationRate();
        testAdditionalMetricsHandleZeroDenominators();
        testUnadjudicatedAssociationCannotBeMarkedCorrect();
        testNonApplicableScopeChecksExcluded();
        testUnresolvedNonCorrosionAssociationIsReported();
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    std::cout << "All evaluation engine tests passed.\n";
    return 0;
}
