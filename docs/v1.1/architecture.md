# PromptBench-CV — Architecture

**Version:** 1.1
**Project:** PromptBench-CV
**Status:** Final V1 implementation architecture

## 1. Purpose

PromptBench-CV is a compact, single-agent inspection-classification and prompt-evaluation application. It evaluates prepared visible corrosion evidence for identified tower components while demonstrating:

- Agent architecture and responsibility separation.
- Explicit input and output contracts.
- Controlled model interaction through a replaceable adapter.
- Structured response parsing and validation.
- Deterministic processing and decision-making in the C++ core.
- Evaluation, prompt comparison and reproducible experiment reporting.
- A custom-inspection workflow that does not require evaluation ground truth.

The project is a simulated engineering prototype. It is not an official inspection, engineering approval or safety-certification system.

## 2. System architecture

The application uses Python for orchestration and C++17 for the authoritative environment-processing, validation, decision-policy and evaluation components. `pybind11` exposes the C++ processing core to Python.

### 2.1 High-level processing flow

**Evaluation workflow**

```text
Evaluation Case Loader
        |
        v
Evaluation Runner
        |
        v
Python Agent Pipeline
        |
        +--> Prompt Builder
        |        |
        |        v
        |    Model Adapter
        |        |
        |        v
        |    Raw Model Response
        |        |
        |        v
        |    Proposal Parsing
        |
        v
CppCoreAdapter
        |
        v
C++ Processing Core
        |
        +--> Inspection Integrity Validation
        +--> Proposal / Semantic Validation
        +--> Decision Policy
        +--> Component / Inspection Evaluation
        |
        v
Evaluation Results and Metrics
        |
        v
Terminal Reports / Experiment Artifacts
```

**Custom inspection workflow**

```text
User-supplied Inspection JSON
        |
        v
Custom Inspection Parser
        |
        v
Target Selection
        |
        v
Python Agent Pipeline
        |
        +--> Prompt Builder
        +--> Manually supplied MockModelAdapter response
        +--> Proposal Parsing
        |
        v
CppCoreAdapter
        |
        v
C++ Processing Core
        |
        v
Proposal and C++ Result Display
```

The custom workflow does not load evaluation fixtures or evaluator ground truth.

### 2.2 Technology responsibilities

| Technology | Responsibility |
|---|---|
| C++17 | Inspection/environment contracts, integrity and semantic validation, decision policy, evaluation logic and metrics |
| Python | Agent orchestration, prompt construction, model-adapter interface, evaluation-case loading, experiment orchestration and CLI |
| pybind11 | Python-to-C++ binding |
| JSON | Inspection, proposal, fixture and report interchange |
| CMake | C++ build, test executable and Python extension configuration |
| CTest | Execution of registered C++ tests |

## 3. Application components

### 3.1 CLI

**Implementation:** `src/promptbench_cv/cli.py`

The terminal interface exposes five workflows:

1. Run the evaluation suite.
2. Explore an individual evaluation case.
3. Inspect inspection details for a selected case.
4. Compare baseline prompt B1 with candidate prompt C1.
5. Run a custom inspection.

The CLI delegates processing to the relevant Python modules. It is an interface and orchestration entry point, not the owner of domain decision logic.

### 3.2 Evaluation case loader

**Implementation:** `src/promptbench_cv/evaluation_case_loader.py`

The loader parses evaluation-case JSON into Python domain records. An evaluation case separates:

- `agent_input`: inspection data and target-evidence assignments.
- `mock_responses`: deterministic raw responses used by the test harness.
- `evaluator_data`: ground truth, expected component and inspection results, association adjudications, expected execution outcomes and failure tags.

The loader validates required fields, types, enumerations, uniqueness and cross-record references.

It also exposes `parse_inspection_data()` for parsing an inspection object independently of the complete evaluation-case structure. The custom-inspection parser uses this entry point.

### 3.3 Python agent pipeline

**Implementation:** `src/promptbench_cv/pipeline.py`

`run_agent()` is the orchestration boundary for one target assessment. Its processing sequence is:

1. Ask the C++ core to validate inspection integrity.
2. Reject the workflow if inspection integrity validation fails.
3. Build a target-scoped prompt.
4. Invoke the supplied `ModelAdapter`.
5. Parse the raw JSON response into an `AgentProposal`.
6. Submit the inspection and proposal to the C++ core.
7. Return both the parsed proposal and the C++ result in `AgentRunResult`.

The pipeline does not independently implement the authoritative C++ decision policy.

### 3.4 Prompt builder and prompt versions

**Implementation:** `src/promptbench_cv/prompt_builder.py`
**Prompt definitions:** `src/promptbench_cv/prompt_templates.py`

The prompt builder constructs a prompt for one selected component. It includes the target's assessment metadata, target-scoped evidence and applicable resolved detections.

Evidence must belong to the inspection and must be eligible for the selected target. Evidence with no resolved association to that target is rejected by the prompt-building boundary.

The builder supports two prompt versions:

- **B1:** baseline prompt.
- **C1:** candidate prompt with a stricter response-format and evidence-reference contract.

B1 is the default prompt version in the pipeline and evaluation runner unless another version is explicitly supplied. Prompt instructions do not contain evaluator ground truth or expected evaluation outcomes.

### 3.5 Model adapter

**Implementation:** `src/promptbench_cv/model_adapter.py`

The model interface is defined by the Python `ModelAdapter` protocol:

```python
class ModelAdapter(Protocol):
    def generate(self, prompt: str) -> str:
        ...
```

V1 supplies `MockModelAdapter`, which returns a fixed, preconfigured response. It does not interpret the prompt or generate a response based on its contents.

The adapter boundary makes the pipeline replaceable without making a live model dependency part of the V1 test workflow. A future adapter would need to implement the same interface and would require separate integration and evaluation work.

### 3.6 Proposal parsing

**Implementation:** `src/promptbench_cv/pipeline.py`

The raw adapter response is parsed as JSON and must be an object containing exactly:

- `classification`
- `evidence_references`
- `reasoning_summary`
- `unknown_reason`

The parser validates the classification and optional UNKNOWN reason against the project's enumerations, checks evidence-reference list types and checks the reasoning summary type. The resulting `AgentProposal` is then passed to the C++ core.

Parsing a response successfully does not make its classification authoritative. The C++ core performs the subsequent validation and decision processing.

### 3.7 Python-to-C++ adapter

**Implementation:** `src/promptbench_cv/cpp_core_adapter.py`

`CppCoreAdapter` serializes Python inspection and proposal records to JSON and invokes the functions exposed by the `_promptbench_core` extension.

The adapter provides the Python boundary for C++ operations, including inspection validation and component/inspection evaluation. It also decodes C++ results into Python dictionaries for orchestration and reporting.

The adapter translates data between language boundaries; it does not replace the C++ validation or decision logic.

### 3.8 C++ processing core

**Implementation:** `cpp/include/`, `cpp/src/`

The C++17 library is the authoritative implementation for the project's deterministic processing rules. Its responsibilities include:

- Inspection loading and integrity checks.
- Environment and domain contract enforcement.
- Proposal and semantic validation.
- Evidence and target association checks.
- Component-level decision policy.
- Inspection-level policy and evaluation.
- Evaluation metric calculation.

The core is built as `promptbench_environment` and linked into the Python extension and C++ test executables.

The project maintains a distinction between the agent's proposal and the accepted/processed component classification. A model response is not automatically authoritative.

### 3.9 Evaluation runner

**Implementation:** `src/promptbench_cv/evaluation_runner.py`

The evaluation runner loads evaluation cases, resolves target evidence and fixture responses, and executes the agent pipeline for each target.

It records execution stage, execution status, model invocation count, C++ results and execution errors. It then builds evaluation payloads while keeping evaluator-only information separate from the agent's input.

The runner supports execution using a selected prompt version and controlled paired execution of B1 and C1.

### 3.10 Evaluation and reporting

**Implementations:**

- `src/promptbench_cv/evaluation_models.py`
- `src/promptbench_cv/terminal_report.py`
- `src/promptbench_cv/experiment_report.py`

The C++ evaluation engine calculates the project's evaluation metrics. Python orchestrates the evaluation and presents the results; it does not reimplement the metric calculations.

The terminal reporting module displays evaluation, case, inspection and prompt-comparison results.

The experiment-report module writes paired prompt-comparison results as JSON and Markdown under:

```text
reports/experiments/
```

The report records the experiment identity and time, objective and hypothesis, dataset fingerprint, prompt hashes, configuration, aggregate metrics, per-case comparisons, limitations and conclusion.

### 3.11 Custom Inspection Runner

**Implementation:** `src/promptbench_cv/custom_inspection.py`

The custom runner accepts an independent inspection JSON object and a target-evidence assignment list. It validates the input, ensures every inspection target has exactly one assignment, checks that referenced evidence exists, and rejects duplicate or unknown references.

The CLI then allows the user to select one target and supply a mock proposal response. `run_custom_inspection()` reuses the existing `run_agent()` pipeline rather than introducing a separate classification implementation.

The custom workflow:

- Does not require an evaluation-case record.
- Does not require fixture `mock_responses`.
- Does not require `evaluator_data` or ground truth.
- Processes one selected target per execution.
- Uses a manually supplied mock response in V1; it does not invoke a live model.

## 4. Domain model

The principal Python domain records are defined in `src/promptbench_cv/models.py`.

### Inspection

- `inspection_id`
- `targets`
- `evidence`
- `detections`

### TargetComponent

- `component_id`
- `role`
- `is_critical`
- `visibility`
- `coverage_status`
- `detector_capability`

### Evidence

- `evidence_id`
- `source_reference`
- `provenance`

### Detection

- `detection_id`
- `defect_type`
- `evidence_id`
- `associated_component_id`
- `association_status`
- `candidate_component_ids`

### AgentProposal

- `inspection_id`
- `component_id`
- `classification`
- `evidence_references`
- `reasoning_summary`
- `unknown_reason`

### ComponentClassification

- `inspection_id`
- `component_id`
- `classification`
- `unknown_reason`
- `supporting_evidence_ids`

### InspectionDecision

- `inspection_id`
- `status`
- `unresolved_association_count`
- `review_reasons`

Evaluation-specific records are defined separately. Ground truth and expected results are not fields in the inspection object supplied to the agent pipeline.

## 5. Enumerations

The V1 domain includes the following principal enumerations:

- `Classification`: `PRESENT`, `ABSENT`, `UNKNOWN`
- `TargetRole`: `PRIMARY`, `SUPPLEMENTARY`
- `AssociationStatus`: `RESOLVED`, `UNRESOLVED`
- `VisibilityStatus`: `ADEQUATE`, `INADEQUATE`, `UNKNOWN`
- `InspectionStatus`: `ACCEPTED`, `ACCEPTED_WITH_EXCEPTIONS`, `REVIEW_REQUIRED`
- `UnknownReason`: `INSUFFICIENT_VISIBILITY`, `INSUFFICIENT_COVERAGE`, `CAPABILITY_UNVERIFIED`, `ASSOCIATION_UNRESOLVED`, `INSUFFICIENT_EVIDENCE`, `OTHER`

Coverage status and detector capability use tri-state values: `true`, `false`, or `null` (not established).

## 6. Responsibility boundaries and data isolation

The system preserves the following authority boundaries:

1. The agent pipeline coordinates one target assessment.
2. The prompt builder supplies only target-scoped inspection information.
3. The model adapter returns a raw response; in V1 this is a fixed mock response.
4. The proposal parser converts the response into a typed proposal and checks its response contract.
5. The C++ core validates and processes the proposal and applies deterministic policy.
6. The evaluator compares processed results against evaluator-only ground truth.
7. Reporting presents the results and experiment records.

Ground truth and expected evaluation outcomes must never be passed into the prompt builder or model adapter. Evaluation data remains separate from agent input.

No model response is automatically authoritative. Proposal validity and accepted classification are distinct concerns.

## 7. Core invariants

1. Component identifiers must be unique within an inspection.
2. Every detection must reference existing evidence.
3. A resolved association must reference a component in the inspection scope.
4. An unresolved association must not silently identify a component.
5. Every classification must identify its target component.
6. `UNKNOWN` requires an UNKNOWN reason.
7. `PRESENT` and `ABSENT` must not carry an UNKNOWN reason.
8. `ABSENT` requires adequate visibility, established coverage and suitable detector capability.
9. Evidence references must belong to the relevant inspection and be eligible for the target.
10. Ground truth must remain isolated from agent input.
11. A proposal must pass the relevant validation and decision boundaries before it can produce an accepted component classification.

## 8. Implementation structure

The principal source layout is:

```text
PromptBench-CV/
├── CMakeLists.txt
├── build.sh
├── cpp/
│   ├── include/
│   ├── src/
│   └── tests/
├── data/
│   ├── evaluation/
│   │   └── cases/
│   └── fixtures/
├── docs/
├── reports/
│   └── experiments/
├── src/
│   └── promptbench_cv/
│       ├── cli.py
│       ├── contracts.py
│       ├── cpp_core_adapter.py
│       ├── custom_inspection.py
│       ├── decision_policy.py
│       ├── evaluation_case_loader.py
│       ├── evaluation_models.py
│       ├── evaluation_runner.py
│       ├── experiment_report.py
│       ├── evidence_eligibility.py
│       ├── model_adapter.py
│       ├── models.py
│       ├── pipeline.py
│       ├── prompt_builder.py
│       ├── prompt_templates.py
│       └── terminal_report.py
└── tests/
```

The Python command-line entry point is:

```bash
PYTHONPATH=src:build/python python -m promptbench_cv.cli
```

The C++ library, test executables and Python extension are configured and built through the root `CMakeLists.txt`. The `build.sh` script provides the automated build-and-test workflow.

## 9. V1 scope boundary

The implementation includes:

- One task-specific agent.
- Task 001 — Visible Corrosion Evidence Classification.
- A replaceable model-adapter interface with deterministic mock implementation.
- Target-scoped prompt construction and B1/C1 prompt versions.
- Python orchestration and C++17 validation, decision and evaluation core.
- Synthetic evaluation fixtures.
- Controlled prompt comparison and experiment reporting.
- A custom-inspection runner with manually supplied mock proposal.
- A terminal CLI and automated tests.

The following remain outside V1:

- Live LLM/VLM integration.
- Real-world corrosion detection or field validation.
- Production HTTP/API service.
- Database-backed inspection management.
- Multi-agent orchestration.
- Model training or fine-tuning.
- Structural-safety, load-capacity, repair or maintenance decisions.

## 10. Completion objective

V1 is complete when the implemented workflows build and execute reproducibly, the C++ and Python tests pass, the CLI workflows are documented, and the repository clearly states the system's boundaries and limitations.

The architecture is intended to make the separation between agent proposal, deterministic processing and independent evaluation inspectable and testable. It does not claim operational or safety certification.
