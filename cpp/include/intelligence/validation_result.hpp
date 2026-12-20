
#pragma once

#include <string>
#include <vector>

namespace promptbench::intelligence {

enum class ValidationStatus {
    VALID,
    INVALID
};

enum class ValidationIssueCode {
    EMPTY_INSPECTION_ID,
    EMPTY_COMPONENT_ID,
    INSPECTION_MISMATCH,
    UNKNOWN_COMPONENT,
    INVALID_CLASSIFICATION,
    INVALID_UNKNOWN_REASON,
    MISSING_UNKNOWN_REASON,
    UNEXPECTED_UNKNOWN_REASON,
    MISSING_PRESENT_EVIDENCE,
    EMPTY_EVIDENCE_REFERENCE,
    DUPLICATE_EVIDENCE_REFERENCE,
    UNKNOWN_EVIDENCE,
    EVIDENCE_TARGET_MISMATCH
};

struct ValidationIssue {
    ValidationIssueCode code;
    std::string message;
};

struct ValidationResult {
    ValidationStatus status;
    std::vector<ValidationIssue> issues;
};

} // namespace promptbench::intelligence
