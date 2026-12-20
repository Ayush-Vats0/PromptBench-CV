#pragma once

#include "environment/inspection_snapshot.hpp"
#include "intelligence/agent_proposal.hpp"
#include "intelligence/component_classification.hpp"
#include "intelligence/inspection_decision.hpp"

namespace promptbench::intelligence {

class DecisionPolicy {
public:
    // The proposal must have passed SemanticValidator before evaluation.
    ComponentClassification evaluate(const environment::InspectionSnapshot& snapshot, const AgentProposal& proposal) const;

    // Evaluates unresolved associations across the entire inspection.
    InspectionDecision evaluateInspection(const environment::InspectionSnapshot& snapshot) const;
};

} // namespace promptbench::intelligence
