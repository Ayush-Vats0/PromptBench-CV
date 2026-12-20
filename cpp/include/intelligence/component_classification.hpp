#pragma once

#include "intelligence/agent_proposal.hpp"
#include <optional>
#include <string>
#include <vector>

namespace promptbench::intelligence {

struct ComponentClassification {
    std::string inspection_id;
    std::string component_id;

    Classification classification;

    std::optional<UnknownReason> unknown_reason;

    std::vector<std::string> supporting_evidence_ids;
};

} // namespace promptbench::intelligence
