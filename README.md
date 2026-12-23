# PromptBench-CV

**Environment-Based Agentic Inspection & Prompt Evaluation**

PromptBench-CV is a C++17/Python engineering prototype for testing structured, evidence-grounded agent decisions in a simulated tower-inspection workflow.
It focuses on target-specific evidence handling, structured proposal validation, deterministic decision policy, evaluation metrics, controlled prompt comparison,
and reproducible experiment reporting.

> **V1 scope:** Task 001 — Visible Corrosion Evidence Classification. V1 uses synthetic inspection fixtures and deterministic mock model responses.
> It does **not** run a live computer-vision, LLM, or VLM model and is not a field-deployed corrosion-inspection system.

## What the project demonstrates

- A single-agent, target-scoped inspection pipeline.
- Separation between an agent proposal and the authoritative result produced by deterministic validation and decision logic.
- Explicit component classifications: `PRESENT`, `ABSENT`, and `UNKNOWN`.
- Evidence references, component identity, provenance, and target-to-evidence association.
- A C++17 processing and evaluation core exposed to Python through pybind11.
- Versioned prompt templates: baseline **B1** and candidate **C1**.
- Evaluation over a synthetic dataset, with classification, compliance, association, uncertainty, and inspection-status metrics.
- Paired B1/C1 execution and JSON/Markdown experiment reports.
- A custom-inspection workflow that accepts user-supplied inspection JSON and a manually supplied mock proposal without requiring evaluator ground truth.
- A terminal CLI for the main workflows.

## Task 001 — Visible Corrosion Evidence Classification

For each specified tower component, the pipeline assesses whether the supplied evidence supports a visible corrosion finding.

| Classification | Meaning |
|---|---|
| `PRESENT` | Sufficient target-specific evidence supports visible corrosion. |
| `ABSENT` | Visibility, coverage, and relevant detector capability are established, and no corrosion is observed on the target. |
| `UNKNOWN` | The evidence or assessment conditions do not support a defensible definitive classification. |

`ABSENT` is not a synonym for “no detection was returned.” Inadequate visibility, insufficient coverage, unverified detector capability, or
unresolved target association must not silently become an absence finding.

The system does not infer hidden corrosion, structural integrity, load capacity, safety, repair urgency, or maintenance action.
The project's provisional association thresholds are engineering assumptions for a simulated workflow, not industry or safety standards.

## Architecture

The implementation separates orchestration from authoritative processing:

```text
Synthetic evaluation case / custom inspection input
                       |
                       v
             Python agent pipeline
                       |
             Prompt construction
                       |
             ModelAdapter interface
                       |
          Deterministic MockModelAdapter
                       |
              Proposal parsing
                       |
                       v
             C++ processing core
       - environment and domain contracts
       - inspection integrity validation
       - semantic validation
       - decision policy
                       |
                       v
          Component / inspection result
                       |
          +------------+-------------+
          |                          |
          v                          v
   C++ evaluation engine       Terminal reporting
          |
          v
   Evaluation metrics and
   experiment report artifacts
```

**Technology responsibilities**

- **C++17:** Domain and environment contracts, inspection integrity validation, decision policy, and evaluation metrics.
- **Python:** Agent orchestration, prompt construction, model-adapter boundary, mock adapter, evaluation-case loading, execution, experiment reporting, and CLI.
- **pybind11:** In-process Python/C++ integration.
- **JSON/JSONL:** Structured inputs, fixtures, proposals, and report interchange.

The Python layer coordinates processing; it does not replace the C++ core's authoritative validation, decision, or metric calculations.
Ground truth and expected evaluation outcomes are evaluator-only and must not enter agent input or prompt construction.

## Repository layout

```text
PromptBench-CV/
├── cpp/
│   ├── include/                 # C++ domain, environment, evaluation and integration headers
│   ├── src/                     # C++ implementation and pybind11 bindings
│   └── tests/                   # C++ tests
├── data/
│   ├── evaluation/
│   │   └── cases/               # Synthetic evaluation cases (TC-*.json)
│   └── fixtures/                # Inspection fixtures
├── docs/
│   ├── v1.0/                    # Earlier documentation baseline
│   └── v1.1/                    # Current V1 documentation
├── reports/
│   └── experiments/             # Recorded JSON and Markdown experiment reports
├── src/promptbench_cv/          # Python orchestration, adapters, prompts, CLI and reporting
├── tests/                       # Python test suite
├── CMakeLists.txt
├── build.sh
├── pyproject.toml
├── requirements.txt
├── LICENSE
└── README.md
```

## Prerequisites

The documented build environment is Ubuntu Linux. Install the system prerequisites:

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    python3 \
    python3-venv \
    nlohmann-json3-dev
```

The build script uses a project-local Python virtual environment (`.venv`) and installs the pinned Python dependencies listed in `requirements.txt`:

```text
pybind11==3.1.0
pytest==9.2.0
```

## Build and test

Run from the repository root:

```bash
chmod +x build.sh
./build.sh
```

The script:

1. Checks for `python3`, `cmake`, and `c++`.
2. Creates or reuses `.venv`.
3. Installs the Python dependencies from `requirements.txt`.
4. Configures and builds the C++ library and Python extension.
5. Runs the registered C++ tests with CTest.
6. Runs the Python test suite with pytest.

The script then asks whether to launch the CLI. Answer `y` to launch it immediately or `n` to skip.

### Manual build

If you prefer to run the build steps individually:

```bash
python3 -m venv .venv
source .venv/bin/activate

python -m pip install --upgrade pip
python -m pip install -r requirements.txt

cmake -S . -B build \
    -DPython_EXECUTABLE="$(which python)" \
    -Dpybind11_DIR="$(python -m pybind11 --cmakedir)"

cmake --build build --parallel
ctest --test-dir build --output-on-failure

export PYTHONPATH="src:build/python${PYTHONPATH:+:${PYTHONPATH}}"
python -m pytest -v tests
```

## Run the CLI

After a successful build:

```bash
source .venv/bin/activate
PYTHONPATH=src:build/python python -m promptbench_cv.cli
```

The terminal menu provides:

| Option | Workflow |
|---|---|
| `1` | Run the complete evaluation suite. |
| `2` | Explore an individual evaluation case. |
| `3` | Inspect the agent-visible inspection data for a case. |
| `4` | Compare baseline B1 and candidate C1 and generate experiment reports. |
| `5` | Run a custom inspection using supplied JSON and a manually supplied mock proposal. |
| `H` | Display help and usage information. |
| `0` | Exit. |

See the [CLI User Guide](docs/v1.1/cli-user-guide.md) for detailed workflows, input formats, examples, and troubleshooting.

## Evaluation and prompt comparison

The predefined evaluation cases are stored in `data/evaluation/cases/`. Each case separates:

- `agent_input`: inspection information and target-evidence assignments supplied to the agent pipeline.
- `mock_responses`: deterministic raw responses used by the V1 mock adapter.
- `evaluator_data`: ground truth and expected outcomes used only by evaluation.

The C++ evaluation engine calculates the metrics. The reporting layer retains metric values and their numerators and denominators;
a zero denominator is reported as `N/A`, not silently converted to zero. `UNKNOWN` is treated as an abstention and measured separately from the binary confusion matrix.

### B1 versus C1

- **B1:** Baseline prompt.
- **C1:** Candidate prompt with a stricter JSON response and evidence-reference contract.

Option `4` executes both versions against the same evaluation cases and fixture-response configuration, evaluates both result sets through the
C++ evaluation engine, and writes two artifacts under `reports/experiments/`:

```text
prompt-comparison-<UTC timestamp>.json
prompt-comparison-<UTC timestamp>.md
```

The JSON report is machine-readable; the Markdown report is intended for human review. Both share an experiment ID and retain experiment metadata,
dataset and prompt hashes, aggregate metrics, and per-case comparisons.

**Interpretation limitation:** The V1 `MockModelAdapter` returns fixed fixture responses independently of prompt text.
Therefore, identical B1/C1 results do not demonstrate that the prompts are equally effective, nor can this setup establish a real prompt-quality improvement.
The workflow demonstrates controlled execution, evaluation, and reproducible reporting infrastructure only.

## Custom inspection

Option `5` accepts:

1. A custom inspection JSON object containing `inspection` and `target_evidence`.
2. A manually supplied mock proposal JSON object.

The CLI then asks for a target component ID and processes that one target through the existing agent pipeline and C++ processing core.
Every target in the inspection must have exactly one target-evidence assignment, and referenced evidence IDs must exist.

The custom workflow does not require an evaluation case, fixture `mock_responses`, or evaluator ground truth.
It does not call a live model or generate the proposal; the proposal is manually supplied.

The exact JSON schema, an example, and the terminal input procedure are documented in the
[CLI User Guide, Section 9](docs/v1.1/cli-user-guide.md#9-option-5--run-a-custom-inspection).

## Documentation

The current V1 documentation is under [`docs/v1.1/`](docs/v1.1/):

- [Project Scope](docs/v1.1/project_scope.md) — purpose, task definition, V1 boundaries, assumptions, and completion criteria.
- [Architecture](docs/v1.1/architecture.md) — components, processing flow, domain model, and responsibility boundaries.
- [Design Decisions](docs/v1.1/design-decisions.md) — recorded architectural decision records (ADRs).
- [Evaluation Plan](docs/v1.1/evaluation-plan.md) — dataset design, decision evaluation, metrics, failure taxonomy, and prompt-comparison methodology.
- [CLI User Guide](docs/v1.1/cli-user-guide.md) — build, launch, CLI operations, custom input, and troubleshooting.

The `docs/v1.0/` directory retains the earlier documentation baseline.

## Limitations and future work

V1 is deliberately limited to a local, synthetic, mock-based engineering prototype. It does not include:

- Live LLM/VLM API integration or live model-generated responses.
- Live image acquisition or real CV/OCR/VLM inference.
- A representative, field-validated inspection dataset.
- A production HTTP/API service, database, or graphical interface.
- Multi-agent orchestration.
- Official inspection-policy, engineering, or safety certification.
- Structural-safety, fitness-for-service, repair, or maintenance decisions.

Live model integration, real evidence sources, representative datasets, and operational deployment require separate design, permission,
data-handling review, and validation. They are not part of the V1 completion claim.


## Author and Collaboration

- **Author:** Ayush Vats
- **GitHub:** [Ayush-Vats0](https://github.com/Ayush-Vats0)
- **Contact:** 90127732+Ayush-Vats0@users.noreply.github.com

**AI assistance:** ChatGPT (GPT-6)

**Development period:** 28 October 2026 – 23 December 2026

**Collaboration model:** Human-directed, AI-assisted engineering involving requirements analysis, architectural design, domain modelling,
technical discussions, implementation support, debugging, testing strategy, documentation, and code review.

The project was not built through a single large code-generation request. Development followed an incremental engineering and learning approach.
Requirements, architectural boundaries, component responsibilities, data contracts, validation rules, and design alternatives were discussed and examined before
implementation.

The work progressed through bounded engineering blocks. For each block, ChatGPT provided technical explanations, implementation guidance, and code suggestions.
The author reviewed and discussed the proposed designs and implementations, created and integrated the source files locally, and performed builds and
tests incrementally.

Compilation errors, integration issues, test failures, and design questions were examined collaboratively. Implementation decisions were reviewed against
the established requirements and architectural boundaries before proceeding to subsequent development stages.

ChatGPT was not granted direct access to the author's GitHub repository or local WSL Ubuntu development environment. The author retained control of the repository,
source files, development environment, builds, tests, and Git operations throughout the project.

This process was intended not only to produce a working software prototype, but also to establish a clear understanding of its architecture, implementation,
validation mechanisms, evaluation methodology, limitations, and engineering decisions.

The resulting project represents a collaborative development process in which the human author directed the work, made and approved engineering decisions,
maintained the implementation, and verified the software, with ChatGPT serving as a technical discussion, design, and implementation assistant.

This is an independent project and is not an official OpenAI product, endorsement, or partnership.

## Technical Details

- **Languages:** C++17 and Python
- **Build system:** CMake
- **Compiler:** GNU G++ (GCC)
- **C++/Python integration:** pybind11
- **Testing:** CTest-based C++ tests and Python tests using pytest
- **Application:** Environment-Based Agentic Inspection and Prompt Evaluation CLI
- **Processing core:** C++ domain and environment contracts, validation, decision policy, and evaluation engine
- **Orchestration:** Python agent pipeline, prompt construction, model-adapter interface, experiment execution, and reporting
- **Data formats:** JSON and JSONL
- **V1 model integration:** Deterministic mock model adapter; no live model inference

## License

This project is distributed under the [MIT License](LICENSE).

Copyright (c) 2026 Ayush Vats.
