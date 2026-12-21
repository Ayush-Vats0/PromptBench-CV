#pragma once

#include <string>
#include <vector>
#include <optional>

namespace promptbench::environment {

enum class TargetRole {
    PRIMARY,
    SUPPLEMENTARY
};

enum class VisibilityStatus {
    ADEQUATE,
    INADEQUATE,
    UNKNOWN
};

enum class AssociationStatus {
    RESOLVED,
    UNRESOLVED
};

enum class InspectionStatus {
    ACCEPTED,
    ACCEPTED_WITH_EXCEPTIONS,
    REVIEW_REQUIRED
};

struct InspectionState {
    std::string inspection_id;
    std::optional<InspectionStatus> status;
};

struct TargetState {
    std::string component_id;
    TargetRole role;
    bool is_critical;
    VisibilityStatus visibility;
    std::optional<bool> coverage_status;
    std::optional<bool> detector_capability;
};


struct EvidenceState {
    std::string evidence_id;
    std::string source_reference;
    std::string provenance;
};

struct DetectionState {
    std::string detection_id;
    std::string defect_type;
    std::string evidence_id;

    AssociationStatus association_status;

    std::optional<std::string> associated_component_id;
    std::vector<std::string> candidate_component_ids;
};

struct ReinspectionRequest {
    std::string request_id;
    std::string component_id;
};

struct ClassificationProposal {
    std::string request_id;
    std::string component_id;
    std::string classification;
};

struct ReviewRequest {
    std::string request_id;
    std::string component_id;
    std::string reason;
};

} // namespace promptbench::environment
