#pragma once

#include <string>
#include <vector>

namespace promptbench::evaluation {

struct AssociationEvaluation
{
    std::string finding_id;
    bool association_adjudicated{false};
    bool association_matches_ground_truth{false};
};

struct EvaluationObservation
{
    bool schema_valid{false};
    bool semantic_valid{false};

    bool scope_check_applicable{false};
    bool scope_violation{false};

    std::vector<AssociationEvaluation> association_results;
};

}
