# PromptBench-CV — CLI User Guide

## 1. Purpose

This guide explains how to build, test, launch, and operate the PromptBench-CV V1 terminal application.

PromptBench-CV is an environment-based agentic inspection and prompt-evaluation framework for **Task 001: Visible Corrosion Evidence Classification**.
V1 uses synthetic inspection fixtures and deterministic mock model responses. It does not run a live computer-vision model or connect to a live LLM/VLM service.

The CLI provides five workflows:

1. Run the evaluation suite.
2. Explore an individual evaluation case.
3. Inspect the agent-visible inspection data for a case.
4. Compare prompt versions B1 and C1 and generate experiment reports.
5. Run a custom inspection using user-supplied JSON and a manually supplied mock proposal.

## 2. Prerequisites

The documented build environment is Ubuntu Linux with:

- A C++17 compiler and standard build tools.
- CMake.
- Python 3 and `venv`.
- `nlohmann-json3-dev`.
- Python package `pybind11`.

Install the Ubuntu packages:

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    python3 \
    python3-venv \
    nlohmann-json3-dev
```

The build process installs `pybind11` into the project's virtual environment.

## 3. Build and test

Run commands from the repository root.

### 3.1 Automated build and test

The repository provides `build.sh` to prepare the virtual environment, install the Python dependencies specified in `requirements.txt`,
configure CMake, compile the C++ targets and Python extension, run CTest, and execute the Python test scripts.

```bash
chmod +x build.sh
./build.sh
```

The script uses `.venv/bin/python` directly. It can therefore be launched whether or not the shell has already activated the virtual environment.

The script expects the system prerequisites in Section 2 to be installed. It does not install Ubuntu packages or use `sudo`.

### 3.2 Manual build and test

The equivalent manual sequence is:

```bash
python3 -m venv .venv
source .venv/bin/activate

python -m pip install -r requirements.txt

cmake -S . -B build \
    -DPython_EXECUTABLE="$(which python)" \
    -Dpybind11_DIR="$(python -m pybind11 --cmakedir)"

cmake --build build --parallel

ctest --test-dir build --output-on-failure

export PYTHONPATH="src:build/python${PYTHONPATH:+:${PYTHONPATH}}"

python -m pytest -v tests
```

The CMake build creates the C++ library, registered C++ test executables, and the Python extension module under `build/python/`.

A successful test run should report all registered C++ tests passing and complete each Python test script without a non-zero exit status.

## 4. Launching the CLI

From the repository root, activate the virtual environment and launch the application:

```bash
source .venv/bin/activate
PYTHONPATH=src:build/python python -m promptbench_cv.cli
```

The CLI displays this menu:

```text
MAIN MENU
----------------------------------------------------------------
1. Run evaluation suite
2. Explore individual evaluation case
3. Inspect inspection details
4. Compare baseline B1 vs candidate C1
5. Run custom inspection
H. Help, usage and LICENSE
0. Exit
----------------------------------------------------------------
Select an option:
```

Enter the corresponding number or H and press Enter.
- Options 1 through 5 launch their respective workflows.
- Enter H to display the built-in help, usage and MIT License information.
- After an operation finishes, press Enter when prompted to return to the main menu.
- Enter 0 to exit the application.

## 5. Option 1 — Run evaluation suite

**Purpose:** Execute all predefined evaluation cases and calculate aggregate evaluation metrics.

The application loads the `TC-*.json` files from:

```text
data/evaluation/cases/
```

It executes the agent pipeline for the cases, checks execution outcomes, and sends the resulting evaluation payloads to the C++ evaluation engine.

The terminal report includes:

- Number of evaluation cases and targets.
- Model invocation count.
- Targets rejected before model invocation.
- Execution mismatches.
- Confusion matrix: TP, FP, TN and FN.
- Precision, recall, F1 and false-positive rate.
- UNKNOWN rate and UNKNOWN reason counts.
- Schema and semantic compliance.
- Target-association accuracy.
- Unresolved-association rate.
- Inspection-status accuracy.

Metrics display their numerator and denominator. A metric with a zero denominator is displayed as `N/A`, not as zero.

**Interpretation:** These results describe the synthetic V1 fixtures and deterministic mock responses.
They are not measurements of a real corrosion-detection model or field performance.

## 6. Option 2 — Explore an individual evaluation case

**Purpose:** Run and inspect one predefined evaluation case.

The CLI lists the available case IDs, for example:

```text
AVAILABLE EVALUATION CASES
------------------------------------------------
- TC-001
- TC-002
...
Enter case ID (e.g. TC-001):
```

Enter a case ID such as `TC-001`.

The case report displays the case description, inspection ID, target execution stages and statuses, model-call counts, component classifications,
UNKNOWN reasons, supporting evidence, execution mismatches, and per-case evaluation metrics.

If the case ID is not found, the CLI reports the unknown ID and returns to the menu.

## 7. Option 3 — Inspect inspection details

**Purpose:** Examine the inspection information exposed to the agent for a selected evaluation case.

Select a case ID when prompted. The report displays:

1. Target components and their role, criticality, visibility, coverage and detector-capability information.
2. Available evidence records and provenance.
3. Target-to-evidence assignments.
4. Detection records and their component-association status.

This option is an inspection-data explorer. It displays agent-visible inspection information; it is not a ground-truth report.

## 8. Option 4 — Compare prompt versions B1 and C1

**Purpose:** Execute the baseline and candidate prompt versions against the same predefined evaluation cases and compare their evaluation results.

- **B1** is the baseline prompt.
- **C1** is the candidate prompt with a stricter output contract.

The workflow executes both prompt versions under the controlled V1 fixture configuration, evaluates both result sets through the C++ evaluation engine,
and displays aggregate metric and per-case comparisons.

After the comparison, the application writes two experiment artifacts to:

```text
reports/experiments/
```

The files share an experiment ID:

```text
prompt-comparison-<UTC timestamp>.json
prompt-comparison-<UTC timestamp>.md
```

The JSON file is the machine-readable record. The Markdown file is the human-readable report. The report records the experiment configuration,
dataset fingerprint, prompt hashes, aggregate metrics, paired case comparisons, limitations and conclusion.

### Important interpretation limitation

The V1 `MockModelAdapter` returns fixed fixture responses independently of the prompt text. Consequently, B1 and C1 cannot demonstrate a real
prompt-quality improvement in this setup. The comparison validates controlled execution, evaluation and reproducible reporting infrastructure.
It does not measure actual model behaviour or prompt effectiveness.

The dataset is small and synthetic; it does not establish field performance or statistical generalization.

## 9. Option 5 — Run a custom inspection

**Purpose:** Process a user-supplied inspection without loading an evaluation case or its evaluator ground truth.

The workflow accepts two separate JSON inputs:

1. Custom inspection JSON, containing the inspection and target-evidence assignments.
2. Mock model proposal JSON, supplied manually by the user.

The CLI then asks which target component to process and runs that target through the existing Python agent pipeline and C++ processing facade.

### 9.1 Custom inspection JSON format

The top-level object must contain exactly two fields:

- `inspection`: an inspection object.
- `target_evidence`: a list assigning evidence IDs to every target component.

Example:

```json
{
  "inspection": {
    "inspection": {
      "inspection_id": "CUSTOM-001"
    },
    "targets": [
      {
        "component_id": "LEG-01",
        "role": "PRIMARY",
        "is_critical": true,
        "visibility": "ADEQUATE",
        "coverage_status": true,
        "detector_capability": true
      }
    ],
    "evidence": [
      {
        "evidence_id": "EV-001",
        "source_reference": "custom-image-001.jpg",
        "provenance": "user-supplied-demo"
      }
    ],
    "detections": [
      {
        "detection_id": "DET-001",
        "defect_type": "CORROSION",
        "evidence_id": "EV-001",
        "associated_component_id": "LEG-01",
        "association_status": "RESOLVED",
        "candidate_component_ids": []
      }
    ]
  },
  "target_evidence": [
    {
      "component_id": "LEG-01",
      "evidence_ids": [
        "EV-001"
      ]
    }
  ]
}
```

This example is a synthetic demonstration record. Replace the IDs and values with data that satisfies the project's inspection contract.

Every target must have exactly one target-evidence assignment. Each referenced evidence ID must exist in the inspection. Duplicate assignments,
duplicate evidence references, unknown targets and unknown evidence IDs are rejected.

### 9.2 Entering multiline JSON

When prompted, paste the complete JSON object. After the closing brace, enter `END` on a separate line:

```text
CUSTOM INSPECTION JSON
Paste or type the content below.
Enter END on a separate line when finished.
----------------------------------------------------------------
{ ... paste the complete JSON object ... }
END
```

Do not include `END` inside the JSON document.

### 9.3 Select a target component

After successful parsing, the CLI prints the inspection ID and available target component IDs.

Enter one of the listed component IDs exactly, for example:

```text
Enter target component ID: LEG-01
```

One target is processed per execution. Return to option 5 to process another target.

### 9.4 Mock model proposal JSON

The CLI next asks for a mock model proposal. The proposal must be a JSON object with the required fields:

```json
{
  "classification": "PRESENT",
  "evidence_references": [
    "EV-001"
  ],
  "reasoning_summary": "Visible corrosion evidence is associated with the target component.",
  "unknown_reason": null
}
```

The supported classification values are `PRESENT`, `ABSENT` and `UNKNOWN`. For an `UNKNOWN` proposal,
provide a valid `unknown_reason` value from the project's defined enum. For `PRESENT` or `ABSENT`, use `null` for `unknown_reason`.

Paste the proposal and finish it with `END` on a separate line, just as with the inspection input.

**This is a manually supplied mock response.** The custom runner does not call a live model or generate a proposal from the prompt.

### 9.5 Understand the result

The terminal report separates two things:

- **Agent proposal:** the parsed proposal supplied through the mock adapter.
- **C++ processing result:** validation status, validation issues, and the component classification returned by the C++ core when available.

A proposal is not automatically authoritative merely because it is syntactically valid. The C++ processing boundary applies the project's validation and decision logic.

## 10. Data and safety boundaries

- Evaluation cases contain `agent_input`, `mock_responses` and `evaluator_data`.
- Ground truth and expected evaluation outcomes belong to evaluator data; they are not part of the agent's inspection input.
- The custom inspection workflow does not require evaluation ground truth, fixture mock responses or evaluator data.
- A custom proposal is supplied manually and is processed through the existing pipeline.
- The project demonstrates visible corrosion evidence classification only. It does not infer hidden corrosion, structural integrity, load capacity,
safety, repair requirements or maintenance decisions.
- V1 uses synthetic fixtures and mock responses. It is not a field-deployed inspection system.

## 11. Troubleshooting

| Symptom | Check |
|---|---|
| `cmake` or `c++` command not found | Install the system prerequisites in Section 2. |
| Python virtual-environment creation fails | Confirm `python3-venv` is installed. |
| CMake cannot find pybind11 | Activate `.venv`, install it with `python -m pip install --upgrade pybind11`, and
  configure using `-Dpybind11_DIR="$(python -m pybind11 --cmakedir)"`. |
| Python cannot import `_promptbench_core` | Rebuild the project and launch with `PYTHONPATH=src:build/python`. |
| No evaluation cases found | Confirm the `data/evaluation/cases/TC-*.json` files are present. |
| Invalid custom inspection JSON | Check JSON syntax, exact field names and required object/list types. |
| Missing target-evidence assignment | Add exactly one `target_evidence` entry for every target component. |
| Unknown target or evidence ID | Ensure each ID matches a record in the inspection. |
| Invalid proposal classification or UNKNOWN reason | Use the enum values defined by the project. |
| CLI reports input ended before `END` | Paste the complete input and finish with `END` on a separate line. |

For build failures, retain the first CMake/compiler error and the command output preceding it. Later errors may be consequences of the first failure.

## 12. V1 limitations

The V1 CLI is a local terminal application. The project does not include:

- Live LLM/VLM integration.
- A production HTTP/API service.
- A database-backed inspection-management system.
- A GUI.
- Multi-agent orchestration.
- Real-world corrosion detection or field validation.

These capabilities are outside the frozen V1 scope.
