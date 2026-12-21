#include "environment/action.hpp"
#include "environment/action_result.hpp"
#include "environment/in_memory_inspection_environment.hpp"
#include "environment/inspection_environment.hpp"
#include "environment/observation.hpp"
#include "environment/inspection_snapshot.hpp"
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <variant>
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

// Compile-time interface contracts.

static_assert(std::is_abstract<InspectionEnvironment>::value, "InspectionEnvironment must remain abstract.");

static_assert(!std::is_copy_constructible<InspectionEnvironment>::value, "InspectionEnvironment must not be copied.");

static_assert(std::is_default_constructible<ActionRequest>::value, "ActionRequest must be default constructible.");

static_assert(std::is_default_constructible<Observation>::value, "Observation must be default constructible.");

static_assert(std::is_default_constructible<ActionResult>::value, "ActionResult must be default constructible.");

// Test fixture.

InMemoryInspectionEnvironment createEnvironment()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        },
        {
            "LEG-02",
            TargetRole::SUPPLEMENTARY,
            false,
            VisibilityStatus::INADEQUATE,
            false,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "Synthetic fixture"
        },
        {
            "EV-002",
            "image-002.jpg",
            "Synthetic fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-01",
            {}
        },
        {
            "DET-002",
            "CORROSION",
            "EV-002",
            AssociationStatus::UNRESOLVED,
            std::nullopt,
            {"LEG-01", "LEG-02"}
        }
    };

    return InMemoryInspectionEnvironment{
        inspection,
        targets,
        evidence,
        detections
    };
}

// Test helpers.

void expectStatus(const ActionResult& result, ActionStatus expected)
{

    if (result.status != expected)
    {
        std::cerr
            << "Status mismatch for request: "
            << result.request_id
            << "\nExpected: "
            << static_cast<int>(expected)
            << "\nActual: "
            << static_cast<int>(result.status)
            << '\n';
    }

    REQUIRE(result.status == expected);
}

void expectNoPayload(const ActionResult& result)
{
    REQUIRE(std::holds_alternative<std::monostate>(result.output));
}

// Observation tests.

void testObservation()
{
    auto environment = createEnvironment();

    const Observation observation = environment.observe();

    REQUIRE(observation.inspection_id == "INSP-001");

    REQUIRE(observation.targets.size() == 2);

    REQUIRE(observation.targets[0].component_id == "LEG-01");
    REQUIRE(observation.targets[0].role == "PRIMARY");
    REQUIRE(observation.targets[0].visibility == "ADEQUATE");
    REQUIRE(observation.targets[0].is_critical);
    REQUIRE(observation.targets[0].coverage_status.has_value() && *observation.targets[0].coverage_status);
    REQUIRE(observation.targets[0].detector_capability.has_value() && *observation.targets[0].detector_capability);

    REQUIRE(observation.targets[1].component_id == "LEG-02");
    REQUIRE(observation.targets[1].role == "SUPPLEMENTARY");
    REQUIRE(observation.targets[1].visibility == "INADEQUATE");

    REQUIRE(observation.available_evidence_ids.size() == 2);
    REQUIRE(observation.available_evidence_ids[0] == "EV-001");
    REQUIRE(observation.available_evidence_ids[1] == "EV-002");

    REQUIRE(observation.available_actions.size() == 7);

    REQUIRE(observation.inspection_status == "ACCEPTED");
}

// Snapshot contains the complete environment state
void testSnapshotContents()
{
    auto environment = createEnvironment();

    const InspectionSnapshot snapshot = environment.snapshot();

    // Inspection
    REQUIRE(snapshot.inspection().inspection_id == "INSP-001");
    REQUIRE(snapshot.inspection().status == InspectionStatus::ACCEPTED);

    // Targets
    REQUIRE(snapshot.targets().size() == 2);
    REQUIRE(snapshot.targets()[0].component_id == "LEG-01");
    REQUIRE(snapshot.targets()[1].component_id == "LEG-02");

    // Evidence
    REQUIRE(snapshot.evidence().size() == 2);
    REQUIRE(snapshot.evidence()[0].evidence_id == "EV-001");
    REQUIRE(snapshot.evidence()[1].evidence_id == "EV-002");

    // Detections
    REQUIRE(snapshot.detections().size() == 2);
    REQUIRE(snapshot.detections()[0].detection_id == "DET-001");
    REQUIRE(
        snapshot.detections()[0].association_status ==
        AssociationStatus::RESOLVED
    );

    REQUIRE(snapshot.detections()[1].detection_id == "DET-002");
    REQUIRE(snapshot.detections()[1].association_status == AssociationStatus::UNRESOLVED);
}

// Snapshot remains independent after environment mutation
void testSnapshotIndependence()
{
    auto environment = createEnvironment();

    const InspectionSnapshot snapshot = environment.snapshot();

    // Mutate the environment through an existing write action.
    ActionRequest request{};
    request.request_id = "REQ-SNAPSHOT-001";
    request.action_type = ActionType::ESCALATE_REVIEW;
    request.target_component_id = "LEG-01";
    request.reason = "Snapshot independence test.";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    // The live environment should now reflect the escalation.
    REQUIRE(environment.observe().inspection_status == "REVIEW_REQUIRED");

    // The previously created snapshot must retain its original state.
    REQUIRE(snapshot.inspection().status == InspectionStatus::ACCEPTED);
}

// Snapshot creation does not mutate the environment
void testSnapshotCreationDoesNotMutateEnvironment()
{
    auto environment = createEnvironment();

    const InspectionSnapshot before = environment.snapshot();

    // Create another snapshot.
    const InspectionSnapshot created = environment.snapshot();

    const InspectionSnapshot after = environment.snapshot();

    (void)created;

    // Inspection remains unchanged.
    REQUIRE(before.inspection().inspection_id == after.inspection().inspection_id);

    REQUIRE(before.inspection().status == after.inspection().status);

    // Collection sizes and representative IDs remain unchanged.
    REQUIRE(before.targets().size() == after.targets().size());
    REQUIRE(before.evidence().size() == after.evidence().size());
    REQUIRE(before.detections().size() == after.detections().size());

    REQUIRE(before.targets()[0].component_id == after.targets()[0].component_id);

    REQUIRE(before.evidence()[0].evidence_id == after.evidence()[0].evidence_id);

    REQUIRE(before.detections()[0].detection_id == after.detections()[0].detection_id);
}

// INSPECT_TARGET tests.

void testInspectTarget()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-001";
    request.action_type = ActionType::INSPECT_TARGET;
    request.target_component_id = "LEG-01";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* target = std::get_if<TargetState>(&result.output);

    REQUIRE(target != nullptr);
    REQUIRE(target->component_id == "LEG-01");
    REQUIRE(target->role == TargetRole::PRIMARY);
    REQUIRE(target->is_critical);
    REQUIRE(target->visibility == VisibilityStatus::ADEQUATE);
}

// RETRIEVE_EVIDENCE tests.

void testRetrieveEvidence()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-002";
    request.action_type = ActionType::RETRIEVE_EVIDENCE;
    request.evidence_id = "EV-001";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* evidence = std::get_if<EvidenceState>(&result.output);

    REQUIRE(evidence != nullptr);
    REQUIRE(evidence->evidence_id == "EV-001");
    REQUIRE(evidence->source_reference == "image-001.jpg");
}

// INSPECT_DETECTION tests.

void testInspectDetection()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-003";
    request.action_type = ActionType::INSPECT_DETECTION;
    request.detection_id = "DET-001";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* detection = std::get_if<DetectionState>(&result.output);

    REQUIRE(detection != nullptr);
    REQUIRE(detection->detection_id == "DET-001");
    REQUIRE(detection->evidence_id == "EV-001");
    REQUIRE(detection->association_status == AssociationStatus::RESOLVED);
    REQUIRE(detection->associated_component_id == "LEG-01");
}

// VERIFY_ASSOCIATION tests.

void testVerifyResolvedAssociation()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-004";
    request.action_type = ActionType::VERIFY_ASSOCIATION;
    request.detection_id = "DET-001";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* association =
        std::get_if<AssociationVerification>(&result.output);

    REQUIRE(association != nullptr);
    REQUIRE(association->status == AssociationStatus::RESOLVED);
    REQUIRE(association->associated_component_id == "LEG-01");
    REQUIRE(association->candidate_component_ids.empty());
}

void testVerifyUnresolvedAssociation()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-005";
    request.action_type = ActionType::VERIFY_ASSOCIATION;
    request.detection_id = "DET-002";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* association = std::get_if<AssociationVerification>(&result.output);

    REQUIRE(association != nullptr);
    REQUIRE(association->status == AssociationStatus::UNRESOLVED);
    REQUIRE(association->associated_component_id.empty());
    REQUIRE(association->candidate_component_ids.size() == 2);
    REQUIRE(association->candidate_component_ids[0] == "LEG-01");
    REQUIRE(association->candidate_component_ids[1] == "LEG-02");
}

// Rejection tests.

void testEmptyRequestId()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.action_type = ActionType::INSPECT_TARGET;
    request.target_component_id = "LEG-01";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

void testMissingTargetId()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-006";
    request.action_type = ActionType::INSPECT_TARGET;

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

void testUnknownTargetId()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-007";
    request.action_type = ActionType::INSPECT_TARGET;
    request.target_component_id = "LEG-99";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

void testUnknownEvidenceId()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-008";
    request.action_type = ActionType::RETRIEVE_EVIDENCE;
    request.evidence_id = "EV-99";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

void testUnknownDetectionId()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-009";
    request.action_type = ActionType::INSPECT_DETECTION;
    request.detection_id = "DET-99";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

void testUnexpectedIdentifier()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-010";
    request.action_type = ActionType::INSPECT_TARGET;
    request.target_component_id = "LEG-01";
    request.detection_id = "DET-001";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}


void testUnexpectedFieldsForAllOtherActions()
{
    // RETRIEVE_EVIDENCE must reject an unexpected target ID.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-019";
        request.action_type = ActionType::RETRIEVE_EVIDENCE;
        request.evidence_id = "EV-001";
        request.target_component_id = "LEG-01";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // INSPECT_DETECTION must reject an unexpected evidence ID.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-020";
        request.action_type = ActionType::INSPECT_DETECTION;
        request.detection_id = "DET-001";
        request.evidence_id = "EV-001";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // VERIFY_ASSOCIATION must reject an unexpected reason.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-021";
        request.action_type = ActionType::VERIFY_ASSOCIATION;
        request.detection_id = "DET-001";
        request.reason = "Unexpected parameter.";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // REQUEST_REINSPECTION must reject an unexpected detection ID.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-022";
        request.action_type = ActionType::REQUEST_REINSPECTION;
        request.target_component_id = "LEG-01";
        request.detection_id = "DET-001";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // SUBMIT_CLASSIFICATION must reject an unexpected evidence ID.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-023";
        request.action_type = ActionType::SUBMIT_CLASSIFICATION;
        request.target_component_id = "LEG-01";
        request.proposed_classification = "PRESENT";
        request.evidence_id = "EV-001";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // ESCALATE_REVIEW must reject an unexpected classification.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-024";
        request.action_type = ActionType::ESCALATE_REVIEW;
        request.target_component_id = "LEG-01";
        request.reason = "Human review required.";
        request.proposed_classification = "UNKNOWN";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }
}


void testEmptyIdentifier()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-011";
    request.action_type = ActionType::RETRIEVE_EVIDENCE;
    request.evidence_id = "";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

// Invalid classification request test.

void testInvalidClassificationRequest()
{
    auto environment = createEnvironment();

    ActionRequest request{};
    request.request_id = "REQ-012";
    request.action_type = ActionType::SUBMIT_CLASSIFICATION;

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::REJECTED);
    expectNoPayload(result);
}

// Read-only behavior test.

void testReadActionsDoNotMutateEnvironment()
{
    auto environment = createEnvironment();

    const Observation before = environment.observe();

    ActionRequest request{};
    request.request_id = "REQ-013";
    request.action_type = ActionType::INSPECT_TARGET;
    request.target_component_id = "LEG-01";

    environment.execute(request);

    const Observation after = environment.observe();

    REQUIRE(before.inspection_id == after.inspection_id);
    REQUIRE(before.targets.size() == after.targets.size());
    REQUIRE(before.available_evidence_ids == after.available_evidence_ids);
    REQUIRE(before.available_actions == after.available_actions);
    REQUIRE(before.inspection_status == after.inspection_status);

    for (std::size_t i = 0; i < before.targets.size(); ++i) {
        REQUIRE(before.targets[i].component_id == after.targets[i].component_id);
        REQUIRE(before.targets[i].visibility == after.targets[i].visibility);
    }
}

// Constructor validation test.

void testValidEmptyInitialState()
{
    bool threw = false;

    try {
        InspectionState inspection{
            "INSP-002",
            InspectionStatus::ACCEPTED
        };

        std::vector<TargetState> targets;
        std::vector<EvidenceState> evidence;
        std::vector<DetectionState> detections;

        InMemoryInspectionEnvironment environment{
            inspection,
            targets,
            evidence,
            detections
        };

        (void)environment;
    }
    catch (const std::invalid_argument&) {
        threw = true;
    }

    // An empty target/evidence set is valid, so no exception is expected.
    REQUIRE(!threw);
}

void testRequestReinspection()
{
    auto environment = createEnvironment();

    // Valid request.
    ActionRequest request{};
    request.request_id = "REQ-013";
    request.action_type = ActionType::REQUEST_REINSPECTION;
    request.target_component_id = "LEG-01";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* reinspection = std::get_if<ReinspectionRequest>(&result.output);

    REQUIRE(reinspection != nullptr);
    REQUIRE(reinspection->request_id == "REQ-013");
    REQUIRE(reinspection->component_id == "LEG-01");

    // Invalid target.
    ActionRequest invalid_request{};
    invalid_request.request_id = "REQ-014";
    invalid_request.action_type = ActionType::REQUEST_REINSPECTION;
    invalid_request.target_component_id = "UNKNOWN-TARGET";

    const ActionResult invalid_result = environment.execute(invalid_request);

    expectStatus(invalid_result, ActionStatus::REJECTED);
    expectNoPayload(invalid_result);
}

void testSubmitClassification()
{
    auto environment = createEnvironment();

    // Valid classification proposal.
    ActionRequest request{};
    request.request_id = "REQ-015";
    request.action_type = ActionType::SUBMIT_CLASSIFICATION;
    request.target_component_id = "LEG-01";
    request.proposed_classification = "PRESENT";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* proposal = std::get_if<ClassificationProposal>(&result.output);

    REQUIRE(proposal != nullptr);
    REQUIRE(proposal->request_id == "REQ-015");
    REQUIRE(proposal->component_id == "LEG-01");
    REQUIRE(proposal->classification == "PRESENT");

    // Unsupported classification value.
    ActionRequest invalid_request{};
    invalid_request.request_id = "REQ-016";
    invalid_request.action_type = ActionType::SUBMIT_CLASSIFICATION;
    invalid_request.target_component_id = "LEG-01";
    invalid_request.proposed_classification = "MAYBE";

    const ActionResult invalid_result = environment.execute(invalid_request);

    expectStatus(invalid_result, ActionStatus::REJECTED);
    expectNoPayload(invalid_result);
}

void testEscalateReview()
{
    auto environment = createEnvironment();

    // Valid review escalation.
    ActionRequest request{};
    request.request_id = "REQ-017";
    request.action_type = ActionType::ESCALATE_REVIEW;
    request.target_component_id = "LEG-01";
    request.reason = "Evidence requires human review.";

    const ActionResult result = environment.execute(request);

    expectStatus(result, ActionStatus::SUCCESS);

    const auto* review = std::get_if<ReviewRequest>(&result.output);

    REQUIRE(review != nullptr);
    REQUIRE(review->request_id == "REQ-017");
    REQUIRE(review->component_id == "LEG-01");
    REQUIRE(review->reason == "Evidence requires human review.");

    // Verify the environment state transition.
    const Observation observation = environment.observe();

    REQUIRE(observation.inspection_status == "REVIEW_REQUIRED");

    // Invalid request: missing reason.
    ActionRequest invalid_request{};
    invalid_request.request_id = "REQ-018";
    invalid_request.action_type = ActionType::ESCALATE_REVIEW;
    invalid_request.target_component_id = "LEG-01";

    const ActionResult invalid_result = environment.execute(invalid_request);

    expectStatus(invalid_result, ActionStatus::REJECTED);
    expectNoPayload(invalid_result);
}

void testDuplicateTargetIdsRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        },
        {
            "LEG-01", // Duplicate ID
            TargetRole::SUPPLEMENTARY,
            false,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence;
    std::vector<DetectionState> detections;

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testDetectionWithUnknownEvidenceRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-999", // Does not exist
            AssociationStatus::RESOLVED,
            "LEG-01",
            {}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testResolvedDetectionWithUnknownTargetRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-999", // Unknown target
            {}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testUnresolvedDetectionWithUnknownCandidateRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::UNRESOLVED,
            "",
            {"LEG-01", "LEG-999"} // Second candidate is invalid
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testUnresolvedDetectionWithoutCandidatesRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::UNRESOLVED,
            "",
            {} // No candidate targets
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testUnresolvedDetectionWithResolvedTargetRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::UNRESOLVED,
            "LEG-01", // Contradicts UNRESOLVED status
            {"LEG-01"}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testDuplicateEvidenceIdsRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        },
        {
            "EV-001", // Duplicate ID
            "image-002.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections;

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testDuplicateDetectionIdsRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-01",
            {}
        },
        {
            "DET-001", // Duplicate ID
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-01",
            {}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection,
            targets,
            evidence,
            detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testEmptyTargetIdRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, targets, {}, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testEmptyEvidenceIdRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<EvidenceState> evidence{
        {
            "",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, {}, evidence, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testEmptyDetectionIdRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "",
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-01",
            {}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(inspection, targets, evidence, detections);
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testEmptyInspectionIdRejected()
{
    InspectionState inspection{
        "",
        InspectionStatus::ACCEPTED
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, {}, {}, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testInvalidAssociationStatusRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            static_cast<AssociationStatus>(999),
            "",
            {}
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, targets, evidence, detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testResolvedDetectionWithCandidatesRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        },
        {
            "LEG-02",
            TargetRole::SUPPLEMENTARY,
            false,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    std::vector<EvidenceState> evidence{
        {
            "EV-001",
            "image-001.jpg",
            "synthetic-fixture"
        }
    };

    std::vector<DetectionState> detections{
        {
            "DET-001",
            "CORROSION",
            "EV-001",
            AssociationStatus::RESOLVED,
            "LEG-01",
            {"LEG-02"} // Contradictory candidate
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, targets, evidence, detections
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testInvalidInspectionStatusRejected()
{
    InspectionState inspection{
        "INSP-001",
        static_cast<InspectionStatus>(999)
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, {}, {}, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testInvalidTargetRoleRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            static_cast<TargetRole>(999),
            true,
            VisibilityStatus::ADEQUATE,
            true,
            true
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, targets, {}, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

void testWriteActionEdgeCases()
{
    // Classification: unknown target.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-025";
        request.action_type = ActionType::SUBMIT_CLASSIFICATION;
        request.target_component_id = "UNKNOWN-01";
        request.proposed_classification = "PRESENT";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // Classification: empty classification value.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-026";
        request.action_type = ActionType::SUBMIT_CLASSIFICATION;
        request.target_component_id = "LEG-01";
        request.proposed_classification = "";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);
    }

    // Review escalation: unknown target.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-027";
        request.action_type = ActionType::ESCALATE_REVIEW;
        request.target_component_id = "UNKNOWN-01";
        request.reason = "Human review required.";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);

        REQUIRE(environment.observe().inspection_status == "ACCEPTED");
    }

    // Review escalation: empty reason.
    {
        auto environment = createEnvironment();

        ActionRequest request{};
        request.request_id = "REQ-028";
        request.action_type = ActionType::ESCALATE_REVIEW;
        request.target_component_id = "LEG-01";
        request.reason = "";

        const ActionResult result = environment.execute(request);

        expectStatus(result, ActionStatus::REJECTED);
        expectNoPayload(result);

        REQUIRE(environment.observe().inspection_status == "ACCEPTED");
    }
}

void testInvalidVisibilityStatusRejected()
{
    InspectionState inspection{
        "INSP-001",
        InspectionStatus::ACCEPTED
    };

    std::vector<TargetState> targets{
        {
            "LEG-01",
            TargetRole::PRIMARY,
            true,
            static_cast<VisibilityStatus>(999),
            true,
            true
        }
    };

    bool exception_thrown = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            inspection, targets, {}, {}
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);
}

int main()
{
    testObservation();
    testSnapshotContents();
    testSnapshotIndependence();
    testSnapshotCreationDoesNotMutateEnvironment();
    testInspectTarget();
    testRetrieveEvidence();
    testInspectDetection();
    testVerifyResolvedAssociation();
    testVerifyUnresolvedAssociation();
    testEmptyRequestId();
    testMissingTargetId();
    testUnknownTargetId();
    testUnknownEvidenceId();
    testUnknownDetectionId();
    testUnexpectedIdentifier();
    testUnexpectedFieldsForAllOtherActions();
    testEmptyIdentifier();
    testInvalidClassificationRequest();
    testReadActionsDoNotMutateEnvironment();
    testValidEmptyInitialState();
    testRequestReinspection();
    testSubmitClassification();
    testEscalateReview();
    testDuplicateTargetIdsRejected();
    testDetectionWithUnknownEvidenceRejected();
    testResolvedDetectionWithUnknownTargetRejected();
    testUnresolvedDetectionWithUnknownCandidateRejected();
    testUnresolvedDetectionWithoutCandidatesRejected();
    testUnresolvedDetectionWithResolvedTargetRejected();
    testDuplicateEvidenceIdsRejected();
    testDuplicateDetectionIdsRejected();
    testEmptyTargetIdRejected();
    testEmptyEvidenceIdRejected();
    testEmptyDetectionIdRejected();
    testEmptyInspectionIdRejected();
    testInvalidAssociationStatusRejected();
    testResolvedDetectionWithCandidatesRejected();
    testInvalidInspectionStatusRejected();
    testInvalidTargetRoleRejected();
    testInvalidVisibilityStatusRejected();
    testWriteActionEdgeCases();

    return 0;
}
