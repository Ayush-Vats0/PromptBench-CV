#pragma once

#include "environment/inspection_snapshot.hpp"
#include "intelligence/agent_proposal.hpp"
#include "intelligence/validation_result.hpp"

namespace promptbench::intelligence {

class SemanticValidator {
public:
    ValidationResult validate(
        const environment::InspectionSnapshot& snapshot,
        const AgentProposal& proposal) const;
};

} // namespace promptbench::intelligence
