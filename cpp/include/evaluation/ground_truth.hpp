#pragma once

#include <string>

namespace promptbench::evaluation {

// Evaluator-only annotation.
// This record must never be included in agent observations or prompts.
struct ComponentGroundTruth
{
    std::string component_id;

    // Whether corrosion is actually present on this component.
    bool corrosion_present;

    // Whether a definitive PRESENT/ABSENT classification
    // is expected for this evaluation case.
    bool definitive_classification_expected;
};

} // namespace promptbench::evaluation
