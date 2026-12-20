#pragma once

#include <optional>
#include <string>
#include <vector>

namespace promptbench::intelligence {

enum class Classification {
    PRESENT,
    ABSENT,
    UNKNOWN
};

enum class UnknownReason {
    INSUFFICIENT_VISIBILITY,
    INSUFFICIENT_COVERAGE,
    CAPABILITY_UNVERIFIED,
    ASSOCIATION_UNRESOLVED,
    INSUFFICIENT_EVIDENCE,
    OTHER
};

struct AgentProposal {
    std::string inspection_id;
    std::string component_id;

    Classification classification;

    std::vector<std::string> evidence_references;

    std::string reasoning_summary;

    std::optional<UnknownReason> unknown_reason;
};

} // namespace promptbench::intelligence
