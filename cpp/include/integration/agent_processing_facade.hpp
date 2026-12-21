#pragma once

#include <string>

namespace promptbench::integration {

class AgentProcessingFacade {
public:
    // Evaluates one agent proposal against an inspection snapshot.
    // Returns validation details and, if valid, a component classification.
    std::string evaluateComponent(const std::string& inspection_json, const std::string& proposal_json) const;

    // Evaluates unresolved associations across the complete inspection.
    std::string evaluateInspection(const std::string& inspection_json) const;

    // Validates structural and cross-record inspection integrity.
    std::string validateInspection(const std::string& inspection_json) const;
};

} // namespace promptbench::integration
