#include "loader/inspection_loader.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
#include <filesystem>
#include <fstream>
#include <utility>
#include <variant>
#include <nlohmann/json.hpp>
#include "environment/in_memory_inspection_environment.hpp"
#include <optional>

#define REQUIRE(condition)                                      \
    do {                                                        \
        if (!(condition)) {                                     \
            throw std::runtime_error(                           \
                "Test requirement failed: " #condition          \
            );                                                  \
        }                                                       \
    } while (false)

using namespace promptbench::environment;

namespace {

const std::string fixture_path = std::string(PROMPTBENCH_TEST_DATA_DIR) + "/inspection_001.json";

// Test 1: The fixture loads successfully.
void testValidFixtureLoads()
{
    InspectionData data = loadInspectionFromJson(fixture_path);

    REQUIRE(!data.inspection.inspection_id.empty());

    std::cout << "[PASS] Valid fixture loads\n";
}

// Test 2: All expected records are loaded.
void testExpectedRecordCounts()
{
    InspectionData data = loadInspectionFromJson(fixture_path);

    REQUIRE(data.targets.size() == 2);
    REQUIRE(data.evidence.size() == 2);
    REQUIRE(data.detections.size() == 2);

    std::cout << "[PASS] Expected record counts\n";
}

// Test 3: Enum and association conversions are correct.
void testDetectionConversion()
{
    InspectionData data = loadInspectionFromJson(fixture_path);

    const DetectionState& resolved = data.detections.at(0);
    const DetectionState& unresolved = data.detections.at(1);

    REQUIRE(resolved.association_status == AssociationStatus::RESOLVED);
    REQUIRE(resolved.associated_component_id == "LEG-01");
    REQUIRE(resolved.candidate_component_ids.empty());

    REQUIRE(unresolved.association_status == AssociationStatus::UNRESOLVED);
    REQUIRE(!unresolved.associated_component_id.has_value());
    REQUIRE(unresolved.candidate_component_ids.size() == 2);

    std::cout << "[PASS] Detection conversion\n";
}

std::string createTemporaryFixture(
    const std::string& filename,
    const std::string& contents)
{
    const std::filesystem::path path = std::filesystem::temp_directory_path() / filename;

    std::ofstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to create temporary test fixture");
    }

    file << contents;
    file.close();

    return path.string();
}

using Json = nlohmann::json;

Json createValidDocument()
{
    return {
        {"inspection", {
            {"inspection_id", "INSP-TEST"},
            {"status", "ACCEPTED"}
        }},
        {"targets", Json::array({
            {
                {"component_id", "LEG-TEST"},
                {"role", "PRIMARY"},
                {"is_critical", true},
                {"visibility", "ADEQUATE"},
                {"coverage_status", true},
                {"detector_capability", true}
            }
        })},
        {"evidence", Json::array({
            {
                {"evidence_id", "EV-TEST"},
                {"source_reference", "test-image.jpg"},
                {"provenance", "synthetic-test"}
            }
        })},
        {"detections", Json::array({
            {
                {"detection_id", "DET-TEST"},
                {"defect_type", "CORROSION"},
                {"evidence_id", "EV-TEST"},
                {"association_status", "RESOLVED"},
                {"associated_component_id", "LEG-TEST"},
                {"candidate_component_ids", Json::array()}
            }
        })}
    };
}

void expectInvalidArgument(
    const std::string& path,
    const std::string& test_name)
{
    bool exception_thrown = false;

    try {
        loadInspectionFromJson(path);
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::cout << "[PASS] " << test_name << '\n';
}

void expectRuntimeError(
    const std::string& path,
    const std::string& test_name)
{
    bool exception_thrown = false;

    try {
        loadInspectionFromJson(path);
    }
    catch (const std::runtime_error&) {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::cout << "[PASS] " << test_name << '\n';
}

// Test 4: Missing required top-level field.
void testMissingTopLevelField()
{
    Json document = createValidDocument();
    document.erase("evidence");

    const std::string path = createTemporaryFixture(
        "promptbench_missing_field.json",
        document.dump());

    expectInvalidArgument(path, "Missing top-level field rejected");

    std::filesystem::remove(path);
}

// Test 5: Incorrect JSON type for a Boolean field.
void testIncorrectBooleanType()
{
    Json document = createValidDocument();
    document["targets"][0]["is_critical"] = "true";

    const std::string path = createTemporaryFixture("promptbench_wrong_boolean.json", document.dump());

    expectInvalidArgument(path, "Incorrect Boolean type rejected");

    std::filesystem::remove(path);
}

// Test 6: Unknown enum value.
void testUnknownEnumValue()
{
    Json document = createValidDocument();
    document["targets"][0]["role"] = "UNKNOWN_ROLE";

    const std::string path = createTemporaryFixture("promptbench_unknown_enum.json", document.dump());

    expectInvalidArgument(path, "Unknown enum value rejected");

    std::filesystem::remove(path);
}

// Test 7: Malformed JSON syntax
void testMalformedJson()
{
    const std::string path = createTemporaryFixture(
        "promptbench_malformed.json",
        R"({"inspection": {"inspection_id": "INSP-001", )");

    expectRuntimeError(path, "Malformed JSON rejected");

    std::filesystem::remove(path);
}

//Test 8: Incorrect top-level array type
void testIncorrectTopLevelArrayType()
{
    Json document = createValidDocument();

    document["targets"] = {
        {"component_id", "LEG-TEST"}
    };

    const std::string path = createTemporaryFixture("promptbench_wrong_array_type.json", document.dump());

    expectInvalidArgument(path, "Incorrect top-level array type rejected");

    std::filesystem::remove(path);
}

// Test 9: Json Fixture Initialises Env
void testJsonFixtureInitialisesEnvironment()
{
    InspectionData data = loadInspectionFromJson(fixture_path);

    InMemoryInspectionEnvironment environment(
        std::move(data.inspection),
        std::move(data.targets),
        std::move(data.evidence),
        std::move(data.detections)
    );

    Observation observation = environment.observe();

    // Verify inspection identity.
    REQUIRE(observation.inspection_id == "INSP-001");

    // Verify target data.
    REQUIRE(observation.targets.size() == 2);

    REQUIRE(observation.targets[0].component_id == "LEG-01");
    REQUIRE(observation.targets[0].role == "PRIMARY");
    REQUIRE(observation.targets[0].is_critical);
    REQUIRE(observation.targets[0].coverage_status.has_value() && *observation.targets[0].coverage_status);
    REQUIRE(observation.targets[0].detector_capability.has_value() && *observation.targets[0].detector_capability);

    REQUIRE(observation.targets[1].component_id == "LEG-02");
    REQUIRE(observation.targets[1].role == "SUPPLEMENTARY");
    REQUIRE(!observation.targets[1].is_critical);
    REQUIRE(observation.targets[1].coverage_status.has_value() && !*observation.targets[1].coverage_status);

    // Verify evidence availability.
    REQUIRE(observation.available_evidence_ids.size() == 2);
    REQUIRE(observation.available_evidence_ids[0] == "EV-001");
    REQUIRE(observation.available_evidence_ids[1] == "EV-002");

    // Verify action availability.
    REQUIRE(observation.available_actions.size() == 7);

    std::cout << "[PASS] JSON fixture initialises environment\n";

    // Verify that the first loaded detection is available through the environment.
    ActionRequest request;

    request.request_id = "REQ-LOADER-001";
    request.action_type = ActionType::INSPECT_DETECTION;
    request.detection_id = "DET-001";

    ActionResult result = environment.execute(request);

    REQUIRE(result.status == ActionStatus::SUCCESS);

    const DetectionState* detection = std::get_if<DetectionState>(&result.output);

    REQUIRE(detection != nullptr);
    REQUIRE(detection->detection_id == "DET-001");
    REQUIRE(detection->evidence_id == "EV-001");
    REQUIRE(detection->association_status == AssociationStatus::RESOLVED);
    REQUIRE(detection->associated_component_id == "LEG-01");
    REQUIRE(detection->candidate_component_ids.empty());

   // Verify the unresolved detection too.
   request.request_id = "REQ-LOADER-002";
   request.detection_id = "DET-002";

   result = environment.execute(request);

   REQUIRE(result.status == ActionStatus::SUCCESS);

   detection = std::get_if<DetectionState>(&result.output);

   REQUIRE(detection != nullptr);
   REQUIRE(detection->detection_id == "DET-002");
   REQUIRE(detection->association_status == AssociationStatus::UNRESOLVED);
   REQUIRE(detection->candidate_component_ids.size() == 2);

   std::cout << "[PASS] Loaded detections survive environment construction\n";
}

// Test 10: Unknown Coverage And Capability Preserved
void testUnknownCoverageAndCapabilityPreserved()
{
    Json document = createValidDocument();

    document["targets"][0]["coverage_status"] = nullptr;
    document["targets"][0]["detector_capability"] = nullptr;

    const std::string path = createTemporaryFixture(
        "promptbench_unknown_capability.json",
        document.dump()
    );

    InspectionData data = loadInspectionFromJson(path);

    InMemoryInspectionEnvironment environment(
        std::move(data.inspection),
        std::move(data.targets),
        std::move(data.evidence),
        std::move(data.detections)
    );

    const Observation observation = environment.observe();

    REQUIRE(!observation.targets[0].coverage_status.has_value());
    REQUIRE(!observation.targets[0].detector_capability.has_value());

    std::filesystem::remove(path);

    std::cout << "[PASS] Unknown coverage and detector capability preserved\n";
}

// Test 11: Nonexistent file
void testNonexistentFile()
{
    const std::string path = "/tmp/promptbench_nonexistent_fixture_12345.json";

    std::filesystem::remove(path);

    expectRuntimeError(
        path,
        "Nonexistent JSON file rejected");
}

// Test 12: Empty file
void testEmptyFile()
{
    const std::string path = createTemporaryFixture(
        "promptbench_empty.json",
        "");

    expectRuntimeError(
        path,
        "Empty JSON file rejected");

    std::filesystem::remove(path);
}

//Test 13: Empty collections
void testEmptyCollections()
{
    Json document = createValidDocument();

    document["targets"] = Json::array();
    document["evidence"] = Json::array();
    document["detections"] = Json::array();

    const std::string path = createTemporaryFixture(
        "promptbench_empty_collections.json",
        document.dump());

    InspectionData data = loadInspectionFromJson(path);

    REQUIRE(data.inspection.inspection_id == "INSP-TEST");
    REQUIRE(data.targets.empty());
    REQUIRE(data.evidence.empty());
    REQUIRE(data.detections.empty());

    std::filesystem::remove(path);

    std::cout << "[PASS] Empty collections accepted\n";
}

// Test 14: Missing candidate array
void testMissingCandidateArray()
{
    Json document = createValidDocument();

    document["detections"][0].erase("candidate_component_ids");

    const std::string path = createTemporaryFixture(
        "promptbench_missing_candidates.json",
        document.dump());

    expectInvalidArgument(
        path,
        "Missing candidate array rejected");

    std::filesystem::remove(path);
}

// Test 15: Incorrect candidate element type
void testIncorrectCandidateElementType()
{
    Json document = createValidDocument();

    document["detections"][0]["association_status"] = "UNRESOLVED";
    document["detections"][0]["associated_component_id"] = "";
    document["detections"][0]["candidate_component_ids"] = {
        "LEG-TEST",
        123
    };

    const std::string path = createTemporaryFixture(
        "promptbench_wrong_candidate_type.json",
        document.dump());

    expectInvalidArgument(
        path,
        "Incorrect candidate element type rejected");

    std::filesystem::remove(path);
}

// Test 16: Duplicate candidate IDs
void testDuplicateCandidateIds()
{
    Json document = createValidDocument();

    document["detections"][0]["association_status"] = "UNRESOLVED";
    document["detections"][0]["associated_component_id"] = "";
    document["detections"][0]["candidate_component_ids"] = {
        "LEG-TEST",
        "LEG-TEST"
    };

    const std::string path = createTemporaryFixture(
        "promptbench_duplicate_candidates.json",
        document.dump());

    bool exception_thrown = false;

    try
    {
        InspectionData data = loadInspectionFromJson(path);

        InMemoryInspectionEnvironment environment(
            std::move(data.inspection),
            std::move(data.targets),
            std::move(data.evidence),
            std::move(data.detections)
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::filesystem::remove(path);

    std::cout << "[PASS] Duplicate candidate IDs rejected\n";
}

// Test 17: Invalid candidate reference
void testInvalidCandidateReference()
{
    Json document = createValidDocument();

    document["detections"][0]["association_status"] = "UNRESOLVED";
    document["detections"][0]["associated_component_id"] = nullptr;
    document["detections"][0]["candidate_component_ids"] = {
        "LEG-NONEXISTENT"
    };

    const std::string path = createTemporaryFixture(
        "promptbench_invalid_candidate_reference.json",
        document.dump());

    bool exception_thrown = false;

    try
    {
        InspectionData data = loadInspectionFromJson(path);

        InMemoryInspectionEnvironment environment(
            std::move(data.inspection),
            std::move(data.targets),
            std::move(data.evidence),
            std::move(data.detections)
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::filesystem::remove(path);

    std::cout << "[PASS] Invalid candidate reference rejected\n";
}

// Test 18: Duplicate target IDs
void testDuplicateTargetIdsThroughJson()
{
    Json document = createValidDocument();

    document["targets"].push_back(document["targets"][0]);

    const std::string path = createTemporaryFixture(
        "promptbench_duplicate_targets.json",
        document.dump());

    bool exception_thrown = false;

    try
    {
        InspectionData data = loadInspectionFromJson(path);

        InMemoryInspectionEnvironment environment(
            std::move(data.inspection),
            std::move(data.targets),
            std::move(data.evidence),
            std::move(data.detections)
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::filesystem::remove(path);

    std::cout << "[PASS] Duplicate target IDs rejected through JSON\n";
}

// Test 19: Duplicate evidence IDs
void testDuplicateEvidenceIdsThroughJson()
{
    Json document = createValidDocument();

    document["evidence"].push_back(document["evidence"][0]);

    const std::string path = createTemporaryFixture(
        "promptbench_duplicate_evidence.json",
        document.dump());

    bool exception_thrown = false;

    try
    {
        InspectionData data = loadInspectionFromJson(path);

        InMemoryInspectionEnvironment environment(
            std::move(data.inspection),
            std::move(data.targets),
            std::move(data.evidence),
            std::move(data.detections)
        );
    }
    catch (const std::invalid_argument&)
    {
        exception_thrown = true;
    }

    REQUIRE(exception_thrown);

    std::filesystem::remove(path);

    std::cout << "[PASS] Duplicate evidence IDs rejected through JSON\n";
}

// Test 20: Missing Inspection Status Allowed for Snapshot
void testMissingInspectionStatusAllowedForSnapshotInput()
{
    Json document = createValidDocument();
    document["inspection"].erase("status");

    InspectionData data = loadInspectionFromJsonString(document.dump());

    REQUIRE(!data.inspection.status.has_value());

    bool environment_rejected = false;

    try
    {
        InMemoryInspectionEnvironment environment(
            std::move(data.inspection),
            std::move(data.targets),
            std::move(data.evidence),
            std::move(data.detections)
        );
    }
    catch (const std::invalid_argument&)
    {
        environment_rejected = true;
    }

    REQUIRE(environment_rejected);

    std::cout
        << "[PASS] Missing status allowed for snapshot input "
        << "but rejected by operational environment\n";
}

//Test 21: Json string loading test
void testJsonStringLoading()
{
    const Json document = createValidDocument();

    const InspectionData data = loadInspectionFromJsonString(document.dump());

    REQUIRE(data.inspection.inspection_id == "INSP-TEST");
    REQUIRE(data.inspection.status.has_value());
    REQUIRE(*data.inspection.status == InspectionStatus::ACCEPTED);
    REQUIRE(data.targets.size() == 1);
    REQUIRE(data.evidence.size() == 1);
    REQUIRE(data.detections.size() == 1);

    bool invalid_document_rejected = false;

    Json invalid = document;
    invalid["targets"][0]["is_critical"] = "true";

    try
    {
        loadInspectionFromJsonString(invalid.dump());
    }
    catch (const std::invalid_argument&)
    {
        invalid_document_rejected = true;
    }

    REQUIRE(invalid_document_rejected);

    std::cout << "[PASS] In-memory JSON loading and shared validation\n";
}

// Test 22: Semantic Integrity Deferred to Validator
void testSemanticIntegrityDeferredToValidator()
{
    Json document = createValidDocument();

    document["inspection"]["inspection_id"] = "   ";
    document["targets"][0]["component_id"] = "";
    document["evidence"][0]["evidence_id"] = "";
    document["detections"][0]["detection_id"] = "";

    InspectionData data = loadInspectionFromJsonString(document.dump());

    REQUIRE(data.inspection.inspection_id == "   ");
    REQUIRE(data.targets[0].component_id.empty());
    REQUIRE(data.evidence[0].evidence_id.empty());
    REQUIRE(data.detections[0].detection_id.empty());

    std::cout
        << "[PASS] Semantic integrity checks deferred to validator\n";
}

} // namespace

int main()
{
    try
    {
        testValidFixtureLoads();
        testExpectedRecordCounts();
        testDetectionConversion();
        testMissingTopLevelField();
        testIncorrectBooleanType();
        testUnknownEnumValue();
        testMalformedJson();
        testIncorrectTopLevelArrayType();
        testJsonFixtureInitialisesEnvironment();
        testUnknownCoverageAndCapabilityPreserved();
        testNonexistentFile();
        testEmptyFile();
        testEmptyCollections();
        testMissingCandidateArray();
        testIncorrectCandidateElementType();
        testDuplicateCandidateIds();
        testInvalidCandidateReference();
        testDuplicateTargetIdsThroughJson();
        testDuplicateEvidenceIdsThroughJson();
        testMissingInspectionStatusAllowedForSnapshotInput();
        testJsonStringLoading();
        testSemanticIntegrityDeferredToValidator();
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    std::cout << "\nAll inspection loader tests passed.\n";
    return 0;
}
