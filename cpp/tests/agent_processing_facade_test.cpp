#include "integration/agent_processing_facade.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using Json = nlohmann::json;

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

std::string loadFixture()
{
    const std::string path = std::string(PROMPTBENCH_TEST_DATA_DIR) + "/inspection_001.json";

    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Unable to open inspection fixture.");
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

std::string createValidProposal()
{
    return Json({
        {"inspection_id", "INSP-001"},
        {"component_id", "LEG-01"},
        {"classification", "PRESENT"},
        {"evidence_references", {"EV-001"}},
        {"reasoning_summary", "Corrosion evidence identified."},
        {"unknown_reason", nullptr}
    }).dump();
}

void testValidProposalProducesClassification()
{
    promptbench::integration::AgentProcessingFacade facade;

    const Json result = Json::parse(
        facade.evaluateComponent(
            loadFixture(),
            createValidProposal()
        )
    );

    require(result.at("validation").at("status") == "VALID", "Expected proposal validation to succeed.");

    require(result.contains("component_classification"), "Expected component classification in response.");

    const Json& classification = result.at("component_classification");

    // The unresolved corrosion association takes precedence.
    require(classification.at("classification") == "UNKNOWN", "Expected unresolved association to produce UNKNOWN.");

    require(classification.at("unknown_reason") == "ASSOCIATION_UNRESOLVED", "Expected ASSOCIATION_UNRESOLVED reason.");

    std::cout<< "[PASS] Valid proposal passes through validation and policy\n";
}

void testInvalidProposalDoesNotProduceClassification()
{
    promptbench::integration::AgentProcessingFacade facade;

    Json proposal = Json::parse(createValidProposal());
    proposal["component_id"] = "UNKNOWN-COMPONENT";

    const Json result = Json::parse(
        facade.evaluateComponent(
            loadFixture(),
            proposal.dump()
        )
    );

    require(result.at("validation").at("status") == "INVALID", "Expected proposal validation to fail.");

    require(!result.contains("component_classification"), "Invalid proposal must not produce a classification.");

    require(!result.at("validation").at("issues").empty(), "Expected validation issues for invalid proposal.");

    std::cout<< "[PASS] Invalid proposal is stopped before decision policy\n";
}

void testInspectionEvaluation()
{
    promptbench::integration::AgentProcessingFacade facade;

    const Json result = Json::parse(facade.evaluateInspection(loadFixture()));

    const Json& decision = result.at("inspection_decision");

    require(decision.at("inspection_id") == "INSP-001", "Inspection ID mismatch.");

    require(decision.at("status") == "REVIEW_REQUIRED", "Expected inspection to require review.");

    require(decision.at("unresolved_association_count") == 2, "Expected two unresolved target associations.");

    std::cout<< "[PASS] Inspection-level evaluation returns aggregate decision\n";
}

} // namespace

int main()
{
    try
    {
        testValidProposalProducesClassification();
        testInvalidProposalDoesNotProduceClassification();
        testInspectionEvaluation();

        std::cout<< "\nAll agent processing façade tests passed.\n";

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
