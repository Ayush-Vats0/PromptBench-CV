#include "environment/inspection_snapshot.hpp"
#include "intelligence/decision_policy.hpp"
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define REQUIRE(condition)                                      \
    do {                                                        \
        if (!(condition)) {                                     \
            throw std::runtime_error(                           \
                "Test requirement failed: " #condition          \
            );                                                  \
        }                                                       \
    } while (false)

using namespace promptbench::environment;
using namespace promptbench::intelligence;
namespace environment = promptbench::environment;
using namespace promptbench::intelligence;

namespace {

environment::InspectionSnapshot createSnapshot(
    environment::TargetState target,
    std::vector<environment::DetectionState> detections = {}
) {
    return environment::InspectionSnapshot(
        {"INSP-TEST", environment::InspectionStatus::ACCEPTED},
        {std::move(target)},
        {},
        std::move(detections)
    );
}

environment::InspectionSnapshot createSnapshot(
    std::vector<environment::TargetState> targets,
    std::vector<environment::DetectionState> detections
)
{
    return environment::InspectionSnapshot(
        {"INSP-TEST", environment::InspectionStatus::ACCEPTED},
        std::move(targets),
        {},
        std::move(detections)
    );
}

TargetState createTarget(
    VisibilityStatus visibility = VisibilityStatus::ADEQUATE,
    std::optional<bool> coverage = true,
    std::optional<bool> capability = true
)
{
    return {
        "LEG-TEST",
        TargetRole::PRIMARY,
        true,
        visibility,
        coverage,
        capability
    };
}

AgentProposal createProposal(
    Classification classification = Classification::ABSENT,
    std::vector<std::string> evidenceReferences = {},
    std::optional<UnknownReason> reason = std::nullopt
)
{
    return {
        "INSP-TEST",
        "LEG-TEST",
        classification,
        std::move(evidenceReferences),
        "Test reasoning",
        reason
    };
}

DetectionState createDetection(
    std::string defectType,
    std::string evidenceId,
    AssociationStatus associationStatus,
    std::string associatedComponentId = {},
    std::vector<std::string> candidateComponentIds = {}
)
{
    return {
        "DET-TEST",
        std::move(defectType),
        std::move(evidenceId),
        associationStatus,
        std::move(associatedComponentId),
        std::move(candidateComponentIds)
    };
}

std::vector<environment::TargetState> createTargets(
    std::size_t total,
    std::size_t primary_count = 0,
    std::optional<std::size_t> critical_index = std::nullopt
)
{
    std::vector<environment::TargetState> targets;

    for (std::size_t i = 0; i < total; ++i)
   {
        auto target = createTarget();

        target.component_id = "COMP-" + std::to_string(i);

        target.role = i < primary_count
            ? environment::TargetRole::PRIMARY
            : environment::TargetRole::SUPPLEMENTARY;

        target.is_critical = critical_index.has_value() && *critical_index == i;

        targets.push_back(std::move(target));
    }

    return targets;
}


environment::DetectionState createUnresolvedDetection(
    const std::string& detection_id,
    const std::string& evidence_id,
    std::vector<std::string> candidate_ids,
    const std::string& defect_type = "CORROSION"
)
{
    return {
        detection_id,
        defect_type,
        evidence_id,
        environment::AssociationStatus::UNRESOLVED,
        std::nullopt,
        std::move(candidate_ids)
    };
}

// Test 1: Confirmed corrosion overrides a contradictory ABSENT proposal.
void testConfirmedCorrosionProducesPresent()
{
    const auto snapshot = createSnapshot(
        createTarget(),
        {
            createDetection(
                "CORROSION",
                "EV-001",
                AssociationStatus::RESOLVED,
                "LEG-TEST"
            )
        }
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT)
    );

    REQUIRE(result.classification == Classification::PRESENT);
    REQUIRE(!result.unknown_reason.has_value());
    REQUIRE(result.supporting_evidence_ids.size() == 1);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-001");

    std::cout << "[PASS] Confirmed corrosion produces PRESENT\n";
}

// Test 2: Unresolved corrosion association takes priority.
void testUnresolvedCorrosionProducesUnknown()
{
    const auto snapshot = createSnapshot(
        createTarget(),
        {
            createDetection(
                "CORROSION",
                "EV-002",
                AssociationStatus::UNRESOLVED,
                {},
                {"LEG-TEST"}
            )
        }
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT)
    );

    REQUIRE(result.classification == Classification::UNKNOWN);
    REQUIRE(result.unknown_reason == UnknownReason::ASSOCIATION_UNRESOLVED);
    REQUIRE(result.supporting_evidence_ids.size() == 1);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-002");

    std::cout << "[PASS] Unresolved corrosion produces UNKNOWN\n";
}

// Test 3: Visibility takes priority over confirmed corrosion.
void testInadequateVisibilityProducesUnknown()
{
    const auto snapshot = createSnapshot(
        createTarget(VisibilityStatus::INADEQUATE),
        {
            createDetection(
                "CORROSION",
                "EV-003",
                AssociationStatus::RESOLVED,
                "LEG-TEST"
            )
        }
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT)
    );

    REQUIRE(result.classification == Classification::UNKNOWN);
    REQUIRE(result.unknown_reason == UnknownReason::INSUFFICIENT_VISIBILITY);

    std::cout << "[PASS] Inadequate visibility produces UNKNOWN\n";
}

// Test 4: Agent-proposed PRESENT without confirmed corrosion is insufficient.
void testUnsupportedPresentProducesUnknown()
{
    const auto snapshot = createSnapshot(createTarget());

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(
            Classification::PRESENT,
            {"EV-004"}
        )
    );

    REQUIRE(result.classification == Classification::UNKNOWN);
    REQUIRE(result.unknown_reason == UnknownReason::INSUFFICIENT_EVIDENCE);
    REQUIRE(result.supporting_evidence_ids.size() == 1);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-004");

    std::cout << "[PASS] Unsupported PRESENT produces UNKNOWN\n";
}

// Test 5: Agent-proposed UNKNOWN and its reason are preserved.
void testUnknownProposalPreservesReason()
{
    const auto snapshot = createSnapshot(createTarget());

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(
            Classification::UNKNOWN,
            {"EV-005"},
            UnknownReason::INSUFFICIENT_EVIDENCE
        )
    );

    REQUIRE(result.classification == Classification::UNKNOWN);
    REQUIRE(result.unknown_reason == UnknownReason::INSUFFICIENT_EVIDENCE);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-005");

    std::cout << "[PASS] UNKNOWN proposal preserves its reason\n";
}

// Test 6: Coverage must be explicitly established as true.
void testCoverageMustBeEstablished()
{
    for (const auto coverage : {std::optional<bool>{false}, std::optional<bool>{std::nullopt}})
    {
        const auto snapshot = createSnapshot(
            createTarget(
                VisibilityStatus::ADEQUATE,
                coverage,
                true
            )
        );

        const auto result = DecisionPolicy{}.evaluate(
            snapshot,
            createProposal(Classification::ABSENT)
        );

        REQUIRE(result.classification == Classification::UNKNOWN);
        REQUIRE(result.unknown_reason == UnknownReason::INSUFFICIENT_COVERAGE);
    }

    std::cout << "[PASS] False or unknown coverage prevents ABSENT\n";
}

// Test 7: Detector capability must be explicitly established as true.
void testDetectorCapabilityMustBeEstablished()
{
    for (const auto capability : {std::optional<bool>{false}, std::optional<bool>{std::nullopt}})
    {
        const auto snapshot = createSnapshot(
            createTarget(
                VisibilityStatus::ADEQUATE,
                true,
                capability
            )
        );

        const auto result = DecisionPolicy{}.evaluate(
            snapshot,
            createProposal(Classification::ABSENT)
        );

        REQUIRE(result.classification == Classification::UNKNOWN);
        REQUIRE(result.unknown_reason == UnknownReason::CAPABILITY_UNVERIFIED);
    }

    std::cout << "[PASS] False or unknown capability prevents ABSENT\n";
}

// Test 8: All ABSENT conditions satisfied.
void testValidAbsentClassification()
{
    const auto snapshot = createSnapshot(
        createTarget(
            VisibilityStatus::ADEQUATE,
            true,
            true
        )
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT, {"EV-006"})
    );

    REQUIRE(result.classification == Classification::ABSENT);
    REQUIRE(!result.unknown_reason.has_value());
    REQUIRE(result.supporting_evidence_ids.size() == 1);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-006");

    std::cout << "[PASS] Adequate inspection conditions produce ABSENT\n";
}

// Test 9: Unresolved non-corrosion detections do not trigger
// the component-level unresolved corrosion rule.
void testUnresolvedNonCorrosionDoesNotTriggerUnknown()
{
    const auto snapshot = createSnapshot(
        createTarget(),
        {
            createDetection(
                "CRACK",
                "EV-007",
                AssociationStatus::UNRESOLVED,
                {},
                {"LEG-TEST"}
            )
        }
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT)
    );

    REQUIRE(result.classification == Classification::ABSENT);

    std::cout << "[PASS] Unresolved non-corrosion detection ignored by corrosion policy\n";
}

// Test 10: Duplicate confirmed evidence IDs are returned only once.
void testConfirmedEvidenceIdsAreDeduplicated()
{
    const auto snapshot = createSnapshot(
        createTarget(),
        {
            createDetection(
                "CORROSION",
                "EV-008",
                AssociationStatus::RESOLVED,
                "LEG-TEST"
            ),
            createDetection(
                "corrosion",
                "EV-008",
                AssociationStatus::RESOLVED,
                "LEG-TEST"
            )
        }
    );

    const auto result = DecisionPolicy{}.evaluate(
        snapshot,
        createProposal(Classification::ABSENT)
    );

    REQUIRE(result.classification == Classification::PRESENT);
    REQUIRE(result.supporting_evidence_ids.size() == 1);
    REQUIRE(result.supporting_evidence_ids[0] == "EV-008");

    std::cout << "[PASS] Confirmed evidence IDs are deduplicated\n";
}

// Test 11: No Unresolved Associations
void testNoUnresolvedAssociations()
  {
    DecisionPolicy policy;

    auto snapshot = createSnapshot(
        createTargets(10),
        {}
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::ACCEPTED);
    REQUIRE(decision.unresolved_association_count == 0);
    REQUIRE(decision.review_reasons.empty());
}

// Test 12: Unresolved Association Within Threshold
void testUnresolvedAssociationsWithinThreshold() {
    DecisionPolicy policy;

    auto targets = createTargets(10, 4);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection(
            "DET-1", "EVD-1", {"COMP-4"}
        ),
        createUnresolvedDetection(
            "DET-2", "EVD-2", {"COMP-5"}
        )
    };

    REQUIRE(detections.size() == 2);
    REQUIRE(detections[0].candidate_component_ids.size() == 1);
    REQUIRE(detections[1].candidate_component_ids.size() == 1);
    REQUIRE(detections[0].candidate_component_ids[0] == "COMP-4");
    REQUIRE(detections[1].candidate_component_ids[0] == "COMP-5");

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS);
    REQUIRE(decision.unresolved_association_count == 2);
    REQUIRE(decision.review_reasons.empty());
}

// Test 13: Overall Threshold Exceeded
void testOverallThresholdExceeded()
{
    DecisionPolicy policy;

    auto targets = createTargets(10);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection("DET-1", "EVD-1", {"COMP-0"}),
        createUnresolvedDetection("DET-2", "EVD-2", {"COMP-1"}),
        createUnresolvedDetection("DET-3", "EVD-3", {"COMP-2"})
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::REVIEW_REQUIRED);
    REQUIRE(decision.unresolved_association_count == 3);
    REQUIRE(decision.review_reasons.size() == 1);
}

// Test 14: Primary Threshold Exceeded
void testPrimaryThresholdExceeded()
{
    DecisionPolicy policy;

    auto targets = createTargets(10, 4);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection("DET-1", "EVD-1", {"COMP-0"})
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::REVIEW_REQUIRED);
    REQUIRE(decision.unresolved_association_count == 1);
    REQUIRE(decision.review_reasons.size() == 1);
}

// Test 15: Small denominator requires review
void testSmallDenominatorRequiresReview()
{
    DecisionPolicy policy;

    // N = 2, P = 1.
    auto targets = createTargets(2, 1);

    // One unresolved supplementary target.
    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection("DET-1", "EVD-1", {"COMP-1"})
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::REVIEW_REQUIRED);
    REQUIRE(decision.unresolved_association_count == 1);
    REQUIRE(decision.review_reasons.size() == 1);
    REQUIRE(decision.review_reasons[0] == "Overall unresolved-association threshold exceeded.");
}

// Test 16: Critical Primary Unresolved Requires Review
void testCriticalPrimaryUnresolvedRequiresReview()
{
    DecisionPolicy policy;

    auto targets = createTargets(10, 4, 0);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection("DET-1", "EVD-1", {"COMP-0"})
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::REVIEW_REQUIRED);
    REQUIRE(decision.unresolved_association_count == 1);
    REQUIRE(decision.review_reasons.size() == 2);
    REQUIRE(decision.review_reasons[0] == "Primary unresolved-association threshold exceeded.");
    REQUIRE(decision.review_reasons[1] == "Critical primary target has an unresolved association.");
}

// Test 17: Multiple Detections For Same Target Count Once
void testMultipleDetectionsForSameTargetCountOnce()
{
    DecisionPolicy policy;

    auto targets = createTargets(10);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection("DET-1", "EVD-1", {"COMP-0"}),
        createUnresolvedDetection("DET-2", "EVD-2", {"COMP-0"}),
        createUnresolvedDetection("DET-3", "EVD-3", {"COMP-0"})
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS);
    REQUIRE(decision.unresolved_association_count == 1);
}

// Test 18: Unresolved Non Corrosion Detection is Include
void testUnresolvedNonCorrosionDetectionIsIncluded()
{
    DecisionPolicy policy;

    auto targets = createTargets(10);

    std::vector<environment::DetectionState> detections
    {
        createUnresolvedDetection(
            "DET-1",
            "EVD-1",
            {"COMP-0"},
            "CRACK"
        )
    };

    auto snapshot = createSnapshot(
        std::move(targets),
        std::move(detections)
    );

    const auto decision = policy.evaluateInspection(snapshot);

    REQUIRE(decision.status == environment::InspectionStatus::ACCEPTED_WITH_EXCEPTIONS);
    REQUIRE(decision.unresolved_association_count == 1);
}

} // namespace

int main()
{
    try {
        testConfirmedCorrosionProducesPresent();
        testUnresolvedCorrosionProducesUnknown();
        testInadequateVisibilityProducesUnknown();
        testUnsupportedPresentProducesUnknown();
        testUnknownProposalPreservesReason();
        testCoverageMustBeEstablished();
        testDetectorCapabilityMustBeEstablished();
        testValidAbsentClassification();
        testUnresolvedNonCorrosionDoesNotTriggerUnknown();
        testConfirmedEvidenceIdsAreDeduplicated();
        testNoUnresolvedAssociations();
        testUnresolvedAssociationsWithinThreshold();
        testOverallThresholdExceeded();
        testPrimaryThresholdExceeded();
        testSmallDenominatorRequiresReview();
        testCriticalPrimaryUnresolvedRequiresReview();
        testMultipleDetectionsForSameTargetCountOnce();
        testUnresolvedNonCorrosionDetectionIsIncluded();
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    std::cout << "\nAll decision policy tests passed.\n";
    return 0;
}
