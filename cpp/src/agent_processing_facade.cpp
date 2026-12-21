#include "integration/agent_processing_facade.hpp"
#include "intelligence/semantic_validator.hpp"
#include "intelligence/decision_policy.hpp"
#include "loader/inspection_loader.hpp"
#include "intelligence/inspection_integrity_validator.hpp"
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <utility>

namespace promptbench::integration {
namespace {

using Json = nlohmann::json;

// -----------------------------------------------------------------------------
// Enum conversion: JSON strings -> C++ enums
// -----------------------------------------------------------------------------

promptbench::intelligence::Classification parseClassification(const std::string& value)
{
    using promptbench::intelligence::Classification;

    if (value == "PRESENT") return Classification::PRESENT;
    if (value == "ABSENT") return Classification::ABSENT;
    if (value == "UNKNOWN") return Classification::UNKNOWN;

    throw std::invalid_argument("Unknown classification: " + value);
}

promptbench::intelligence::UnknownReason parseUnknownReason(const std::string& value)
{
    using promptbench::intelligence::UnknownReason;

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

    throw std::invalid_argument("Unknown unknown_reason: " + value);
}

// -----------------------------------------------------------------------------
// Enum conversion: C++ enums -> JSON strings
// -----------------------------------------------------------------------------

std::string toString(promptbench::intelligence::Classification value)
{
    using promptbench::intelligence::Classification;

    switch (value) {
        case Classification::PRESENT: return "PRESENT";
        case Classification::ABSENT: return "ABSENT";
        case Classification::UNKNOWN: return "UNKNOWN";
    }

    throw std::invalid_argument("Invalid Classification enum value.");
}

std::string toString(promptbench::intelligence::UnknownReason value)
{
    using promptbench::intelligence::UnknownReason;

    switch (value)
    {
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

    throw std::invalid_argument("Invalid UnknownReason enum value.");
}

std::string toString(promptbench::intelligence::ValidationStatus value)
{
    using promptbench::intelligence::ValidationStatus;

    switch (value)
    {
        case ValidationStatus::VALID: return "VALID";
        case ValidationStatus::INVALID: return "INVALID";
    }

    throw std::invalid_argument("Invalid ValidationStatus enum value.");
}

std::string toString(promptbench::intelligence::ValidationIssueCode value)
{
    using promptbench::intelligence::ValidationIssueCode;

    switch (value)
    {
        case ValidationIssueCode::EMPTY_INSPECTION_ID:
            return "EMPTY_INSPECTION_ID";

        case ValidationIssueCode::EMPTY_COMPONENT_ID:
            return "EMPTY_COMPONENT_ID";

        case ValidationIssueCode::INSPECTION_MISMATCH:
            return "INSPECTION_MISMATCH";

        case ValidationIssueCode::UNKNOWN_COMPONENT:
            return "UNKNOWN_COMPONENT";

        case ValidationIssueCode::INVALID_CLASSIFICATION:
            return "INVALID_CLASSIFICATION";

        case ValidationIssueCode::INVALID_UNKNOWN_REASON:
            return "INVALID_UNKNOWN_REASON";

        case ValidationIssueCode::MISSING_UNKNOWN_REASON:
            return "MISSING_UNKNOWN_REASON";

        case ValidationIssueCode::UNEXPECTED_UNKNOWN_REASON:
            return "UNEXPECTED_UNKNOWN_REASON";

        case ValidationIssueCode::MISSING_PRESENT_EVIDENCE:
            return "MISSING_PRESENT_EVIDENCE";

        case ValidationIssueCode::EMPTY_EVIDENCE_REFERENCE:
            return "EMPTY_EVIDENCE_REFERENCE";

        case ValidationIssueCode::DUPLICATE_EVIDENCE_REFERENCE:
            return "DUPLICATE_EVIDENCE_REFERENCE";

        case ValidationIssueCode::UNKNOWN_EVIDENCE:
            return "UNKNOWN_EVIDENCE";

        case ValidationIssueCode::EVIDENCE_TARGET_MISMATCH:
            return "EVIDENCE_TARGET_MISMATCH";

        case ValidationIssueCode::NO_TARGETS:
            return "NO_TARGETS";

        case ValidationIssueCode::EMPTY_TARGET_COMPONENT_ID:
            return "EMPTY_TARGET_COMPONENT_ID";

        case ValidationIssueCode::DUPLICATE_TARGET_COMPONENT_ID:
            return "DUPLICATE_TARGET_COMPONENT_ID";

        case ValidationIssueCode::EMPTY_EVIDENCE_ID:
            return "EMPTY_EVIDENCE_ID";

        case ValidationIssueCode::DUPLICATE_EVIDENCE_ID:
            return "DUPLICATE_EVIDENCE_ID";

        case ValidationIssueCode::EMPTY_DETECTION_ID:
            return "EMPTY_DETECTION_ID";

        case ValidationIssueCode::DUPLICATE_DETECTION_ID:
            return "DUPLICATE_DETECTION_ID";

        case ValidationIssueCode::UNKNOWN_DETECTION_EVIDENCE:
            return "UNKNOWN_DETECTION_EVIDENCE";

        case ValidationIssueCode::INVALID_ASSOCIATION_STATUS:
            return "INVALID_ASSOCIATION_STATUS";

        case ValidationIssueCode::DUPLICATE_CANDIDATE_COMPONENT_ID:
            return "DUPLICATE_CANDIDATE_COMPONENT_ID";

        case ValidationIssueCode::UNKNOWN_CANDIDATE_COMPONENT:
            return "UNKNOWN_CANDIDATE_COMPONENT";

        case ValidationIssueCode::MISSING_RESOLVED_COMPONENT:
            return "MISSING_RESOLVED_COMPONENT";

        case ValidationIssueCode::UNKNOWN_RESOLVED_COMPONENT:
            return "UNKNOWN_RESOLVED_COMPONENT";

        case ValidationIssueCode::RESOLVED_DETECTION_HAS_CANDIDATES:
            return "RESOLVED_DETECTION_HAS_CANDIDATES";

        case ValidationIssueCode::UNRESOLVED_DETECTION_HAS_COMPONENT:
            return "UNRESOLVED_DETECTION_HAS_COMPONENT";

        case ValidationIssueCode::UNRESOLVED_DETECTION_MISSING_CANDIDATES:
            return "UNRESOLVED_DETECTION_MISSING_CANDIDATES";
    }

    throw std::invalid_argument("Invalid ValidationIssueCode enum value.");
}

std::string toString(promptbench::environment::InspectionStatus value)
{
    using promptbench::environment::InspectionStatus;

    switch (value)
    {
        case InspectionStatus::ACCEPTED:
            return "ACCEPTED";

        case InspectionStatus::ACCEPTED_WITH_EXCEPTIONS:
            return "ACCEPTED_WITH_EXCEPTIONS";

        case InspectionStatus::REVIEW_REQUIRED:
            return "REVIEW_REQUIRED";
    }

    throw std::invalid_argument("Invalid InspectionStatus enum value.");
}

// -----------------------------------------------------------------------------
// JSON parsing
// -----------------------------------------------------------------------------

promptbench::intelligence::AgentProposal parseProposal(const std::string& proposal_json)
{
    if (proposal_json.empty())
    {
        throw std::invalid_argument("Proposal JSON must not be empty.");
    }

    Json document;

    try
    {
        document = Json::parse(proposal_json);
    }
    catch (const Json::parse_error& error)
    {
        throw std::invalid_argument(std::string("Invalid proposal JSON: ") + error.what());
    }

    if (!document.is_object())
    {
        throw std::invalid_argument("Proposal JSON root must be an object.");
    }

    const auto requireString = [&document](const std::string& field) -> std::string
    {
        const auto it = document.find(field);

        if (it == document.end() || !it->is_string())
        {
            throw std::invalid_argument("Proposal field '" + field + "' must be a string.");
        }

        return it->get<std::string>();
    };

    promptbench::intelligence::AgentProposal proposal;

    proposal.inspection_id = requireString("inspection_id");

    proposal.component_id = requireString("component_id");

    proposal.classification = parseClassification(requireString("classification"));

    proposal.reasoning_summary = requireString("reasoning_summary");

    const auto evidence_it = document.find("evidence_references");

    if (evidence_it == document.end() || !evidence_it->is_array())
    {
        throw std::invalid_argument("Proposal field 'evidence_references' must be an array.");
    }

    for (const auto& item : *evidence_it)
    {
        if (!item.is_string())
        {
            throw std::invalid_argument("Every evidence reference must be a string.");
        }

        proposal.evidence_references.push_back(item.get<std::string>());
    }

    const auto reason_it = document.find("unknown_reason");

    if (reason_it == document.end())
    {
        throw std::invalid_argument("Proposal field 'unknown_reason' is required.");
    }

    if (reason_it->is_null())
    {
        proposal.unknown_reason = std::nullopt;
    }
    else if (reason_it->is_string())
    {
        proposal.unknown_reason = parseUnknownReason(reason_it->get<std::string>());
    }
    else
    {
        throw std::invalid_argument("Proposal field 'unknown_reason' must be a string or null.");
    }

    if (document.size() != 6)
    {
       throw std::invalid_argument("Proposal JSON must contain exactly six fields.");
    }

    return proposal;
}

promptbench::environment::InspectionSnapshot loadSnapshot(const std::string& inspection_json)
{
    auto data = promptbench::environment::loadInspectionFromJsonString(inspection_json);

    return promptbench::environment::InspectionSnapshot(
        std::move(data.inspection),
        std::move(data.targets),
        std::move(data.evidence),
        std::move(data.detections)
    );
}

// -----------------------------------------------------------------------------
// JSON serialization
// -----------------------------------------------------------------------------

Json serializeValidationResult(
    const promptbench::intelligence::ValidationResult& result)
{
    Json issues = Json::array();

    for (const auto& issue : result.issues)
    {
        issues.push_back({
            {"code", toString(issue.code)},
            {"message", issue.message}
        });
    }

    return {
        {"status", toString(result.status)},
        {"issues", std::move(issues)}
    };
}

Json serializeComponentClassification(const promptbench::intelligence::ComponentClassification& result)
{
    Json unknown_reason = nullptr;

    if (result.unknown_reason.has_value())
    {
        unknown_reason = toString(*result.unknown_reason);
    }

    return {
        {"inspection_id", result.inspection_id},
        {"component_id", result.component_id},
        {"classification", toString(result.classification)},
        {"unknown_reason", std::move(unknown_reason)},
        {"supporting_evidence_ids", result.supporting_evidence_ids}
    };
}

Json serializeInspectionDecision(const promptbench::intelligence::InspectionDecision& result)
{
    return {
        {"inspection_id", result.inspection_id},
        {"status", toString(result.status)},
        {"unresolved_association_count", result.unresolved_association_count},
        {"review_reasons", result.review_reasons}
    };
}

} // namespace

// -----------------------------------------------------------------------------
// Public façade operations
// -----------------------------------------------------------------------------

std::string AgentProcessingFacade::evaluateComponent(
    const std::string& inspection_json,
    const std::string& proposal_json) const
{
    const auto snapshot = loadSnapshot(inspection_json);
    const auto proposal = parseProposal(proposal_json);

    const promptbench::intelligence::SemanticValidator validator;

    const auto validation = validator.validate(snapshot, proposal);

    Json response = {{"validation", serializeValidationResult(validation)}};

    if (validation.status == promptbench::intelligence::ValidationStatus::VALID)
    {

        const promptbench::intelligence::DecisionPolicy policy;

        const auto classification = policy.evaluate(snapshot, proposal);

        response["component_classification"] = serializeComponentClassification(classification);
    }

    return response.dump();
}

std::string AgentProcessingFacade::evaluateInspection(const std::string& inspection_json) const
{
    const auto snapshot = loadSnapshot(inspection_json);

    const promptbench::intelligence::DecisionPolicy policy;

    const auto decision = policy.evaluateInspection(snapshot);

    return Json({{"inspection_decision", serializeInspectionDecision(decision)}}).dump();
}

std::string AgentProcessingFacade::validateInspection(const std::string& inspection_json) const
{
    const auto snapshot = loadSnapshot(inspection_json);

    const promptbench::intelligence::InspectionIntegrityValidator validator;

    const auto validation = validator.validate(snapshot);

    return serializeValidationResult(validation).dump();
}

} // namespace promptbench::integration
