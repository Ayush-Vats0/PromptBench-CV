#include "loader/inspection_loader.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace promptbench::environment {

namespace {

using Json = nlohmann::json;

// Returns a required field from a JSON object.
const Json& requireField(
    const Json& object,
    const std::string& field,
    const std::string& context)
{
    if (!object.is_object())
    {
        throw std::invalid_argument(context + " must be a JSON object");
    }

    auto it = object.find(field);

    if (it == object.end())
    {
        throw std::invalid_argument(context + ": missing required field '" + field + "'");
    }

    return *it;
}

// Extracts a string field.
std::string requireString(
    const Json& object,
    const std::string& field,
    const std::string& context)
{
    const Json& value = requireField(object, field, context);

    if (!value.is_string())
    {
        throw std::invalid_argument(context + ": field '" + field + "' must be a string");
    }

    return value.get<std::string>();
}

// Extracts a boolean field.
bool requireBool(
    const Json& object,
    const std::string& field,
    const std::string& context)
{
    const Json& value = requireField(object, field, context);

    if (!value.is_boolean())
    {
        throw std::invalid_argument(context + ": field '" + field + "' must be a boolean");
    }

    return value.get<bool>();
}

std::optional<std::string> requireOptionalString(
    const Json& json,
    const std::string& field,
    const std::string& context)
{
    if (!json.contains(field) || json[field].is_null()) {
        return std::nullopt;
    }

    if (!json[field].is_string()) {
        throw std::runtime_error(
            context + ": field '" + field + "' must be a string"
        );
    }

    return json[field].get<std::string>();
}

std::optional<bool> requireOptionalBool(
    const Json& json,
    const std::string& field,
    const std::string& context)
{
    if (!json.contains(field) || json[field].is_null()) {
        return std::nullopt;
    }

    if (!json[field].is_boolean()) {
        throw std::runtime_error(
            context + ": field '" + field + "' must be a boolean"
        );
    }

    return json[field].get<bool>();
}

// Extracts an array field.
const Json& requireArray(
    const Json& object,
    const std::string& field,
    const std::string& context)
{
    const Json& value = requireField(object, field, context);

    if (!value.is_array())
    {
        throw std::invalid_argument(context + ": field '" + field + "' must be an array");
    }

    return value;
}

// Converts JSON strings into domain enums.

TargetRole parseTargetRole(const std::string& value)
{
    if (value == "PRIMARY")
    {
        return TargetRole::PRIMARY;
    }

    if (value == "SUPPLEMENTARY")
    {
        return TargetRole::SUPPLEMENTARY;
    }

    throw std::invalid_argument("Unknown target role: " + value);
}

VisibilityStatus parseVisibilityStatus(const std::string& value)
{
    if (value == "ADEQUATE")
    {
        return VisibilityStatus::ADEQUATE;
    }

    if (value == "INADEQUATE")
    {
        return VisibilityStatus::INADEQUATE;
    }

    if (value == "UNKNOWN")
    {
        return VisibilityStatus::UNKNOWN;
    }

    throw std::invalid_argument("Unknown visibility status: " + value);
}

InspectionStatus parseInspectionStatus(const std::string& value)
{
    if (value == "ACCEPTED")
    {
        return InspectionStatus::ACCEPTED;
    }

    if (value == "ACCEPTED_WITH_EXCEPTIONS")
    {
        return InspectionStatus::ACCEPTED_WITH_EXCEPTIONS;
    }

    if (value == "REVIEW_REQUIRED")
    {
        return InspectionStatus::REVIEW_REQUIRED;
    }

    throw std::invalid_argument("Unknown inspection status: " + value);
}

AssociationStatus parseAssociationStatus(const std::string& value)
{
    if (value == "RESOLVED")
    {
        return AssociationStatus::RESOLVED;
    }

    if (value == "UNRESOLVED")
    {
        return AssociationStatus::UNRESOLVED;
    }

    throw std::invalid_argument("Unknown association status: " + value);
}

InspectionState parseInspection(const Json& json)
{
    const std::string context = "inspection";

    InspectionState inspection;

    inspection.inspection_id = requireString(json, "inspection_id", context);

    const auto status_it = json.find("status");

    if (status_it != json.end() && !status_it->is_null())
    {
       if (!status_it->is_string())
       {
           throw std::invalid_argument(context + ": field 'status' must be a string or null");
       }

       inspection.status = parseInspectionStatus(status_it->get<std::string>());
    }

    return inspection;
}

TargetState parseTarget(const Json& json, std::size_t index)
{
    const std::string context = "targets[" + std::to_string(index) + "]";

    TargetState target;

    target.component_id = requireString(json, "component_id", context);

    target.role = parseTargetRole(requireString(json, "role", context));

    target.is_critical = requireBool(json, "is_critical", context);

    target.visibility = parseVisibilityStatus(requireString(json, "visibility", context));

    target.coverage_status = requireOptionalBool(json, "coverage_status", context);

    target.detector_capability = requireOptionalBool(json, "detector_capability", context);

    return target;
}

EvidenceState parseEvidence(const Json& json, std::size_t index)
{
    const std::string context = "evidence[" + std::to_string(index) + "]";

    EvidenceState evidence;

    evidence.evidence_id = requireString(json, "evidence_id", context);

    evidence.source_reference = requireString(json, "source_reference", context);

    evidence.provenance = requireString(json, "provenance", context);

    return evidence;
}

DetectionState parseDetection(const Json& json, std::size_t index)
{
    const std::string context = "detections[" + std::to_string(index) + "]";

    DetectionState detection;

    detection.detection_id = requireString(json, "detection_id", context);

    detection.defect_type = requireString(json, "defect_type", context);

    detection.evidence_id = requireString(json, "evidence_id", context);

    detection.association_status = parseAssociationStatus(requireString(json, "association_status", context));

    detection.associated_component_id = requireOptionalString(json, "associated_component_id", context);

    const Json& candidates = requireArray(json, "candidate_component_ids", context);

    for (std::size_t i = 0; i < candidates.size(); ++i)
    {
        if (!candidates[i].is_string())
        {
            throw std::invalid_argument(context + ": candidate_component_ids[" + std::to_string(i) + "] must be a string");
        }

        std::string candidate = candidates[i].get<std::string>();

        detection.candidate_component_ids.push_back(std::move(candidate));
    }

    if (detection.defect_type.empty())
    {
        throw std::invalid_argument(context + ": defect_type must not be empty");
    }

    return detection;
}

InspectionData parseInspectionDocument(const Json& document)
{
    if (!document.is_object())
    {
        throw std::invalid_argument("Inspection JSON root must be an object");
    }

    InspectionData data;

    const Json& inspection_json = requireField(document, "inspection", "root");

    data.inspection = parseInspection(inspection_json);

    const Json& targets_json = requireArray(document, "targets", "root");

    for (std::size_t i = 0; i < targets_json.size(); ++i)
    {
        data.targets.push_back(parseTarget(targets_json[i], i));
    }

    const Json& evidence_json = requireArray(document, "evidence", "root");

    for (std::size_t i = 0; i < evidence_json.size(); ++i)
    {
        data.evidence.push_back(parseEvidence(evidence_json[i], i));
    }

    const Json& detections_json = requireArray(document, "detections", "root");

    for (std::size_t i = 0; i < detections_json.size(); ++i)
    {
        data.detections.push_back(parseDetection(detections_json[i], i));
    }

    return data;
}

} // anonymous namespace

InspectionData loadInspectionFromJsonString(const std::string& json_text)
{
    if (json_text.empty())
    {
        throw std::invalid_argument("Inspection JSON text must not be empty");
    }

    Json document;

    try
    {
        document = Json::parse(json_text);
    }
    catch (const Json::parse_error& error)
    {
        throw std::runtime_error(std::string("Invalid inspection JSON text: ") + error.what());
    }

    return parseInspectionDocument(document);
}

InspectionData loadInspectionFromJson(const std::string& file_path)
{
    if (file_path.empty())
    {
        throw std::invalid_argument("Inspection JSON file path must not be empty");
    }

    std::ifstream input_file(file_path);

    if (!input_file.is_open())
    {
        throw std::runtime_error("Unable to open inspection JSON file: " + file_path);
    }

    Json document;

    try
    {
        input_file >> document;
    }
    catch (const Json::parse_error& error)
    {
        throw std::runtime_error("Invalid JSON in file '" + file_path + "': " + error.what());
    }

    return parseInspectionDocument(document);
}

}
