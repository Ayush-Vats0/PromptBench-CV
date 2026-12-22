#pragma once

#include <string>

namespace promptbench::integration {

class EvaluationFacade {
public:
    // Evaluates individual cases and the combined evaluation batch.
    // Input and output are JSON strings.
    std::string evaluateBatch(
        const std::string& evaluation_json
    ) const;
};

} // namespace promptbench::integration

