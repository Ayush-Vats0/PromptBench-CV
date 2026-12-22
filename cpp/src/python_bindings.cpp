#include "integration/agent_processing_facade.hpp"
#include "integration/evaluation_facade.hpp"

#include <pybind11/pybind11.h>
#include <string>

namespace py = pybind11;

PYBIND11_MODULE(_promptbench_core, module)
{
    module.doc() =
        "Python bindings for the PromptBench-CV C++ core.";

    module.def(
        "evaluate_component",
        [](const std::string& inspection_json,
           const std::string& proposal_json) {

            const promptbench::integration::AgentProcessingFacade facade;

            return facade.evaluateComponent(
                inspection_json,
                proposal_json
            );
        },
        py::arg("inspection_json"),
        py::arg("proposal_json"),
        "Validate and evaluate one component proposal."
    );

    module.def(
        "evaluate_inspection",
        [](const std::string& inspection_json) {

            const promptbench::integration::AgentProcessingFacade facade;

            return facade.evaluateInspection(inspection_json);
        },
        py::arg("inspection_json"),
        "Evaluate inspection-level unresolved associations."
    );

    module.def(
        "validate_inspection",
        [](const std::string& inspection_json) {

            const promptbench::integration::AgentProcessingFacade facade;

            return facade.validateInspection(inspection_json);
        },
        py::arg("inspection_json"),
        "Validate inspection integrity."
    );

    module.def(
        "evaluate_batch",
        [](const std::string& evaluation_json) {

            const promptbench::integration::EvaluationFacade facade;

            return facade.evaluateBatch(evaluation_json);
        },
        py::arg("evaluation_json"),
        "Evaluate individual cases and an aggregate evaluation batch."
    );
}

