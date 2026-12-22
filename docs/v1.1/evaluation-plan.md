# PromptBench-CV — Evaluation Plan

**Project:** PromptBench-CV — Environment-Based Agentic Inspection and Prompt Evaluation Framework
**Version:** 1.1
**Status:** Final V1 evaluation plan

## 1. Purpose

This document defines the evaluation approach for PromptBench-CV V1. It covers the synthetic evaluation dataset, component and inspection-level decision checks, output validation, metrics, failure analysis, and controlled prompt comparison.

V1 uses deterministic evaluation fixtures and mock model responses. This isolates the application contracts, pipeline orchestration, validation, decision policy, evaluation engine and reporting workflow from external model variability.

The evaluation harness demonstrates how a system can be tested and compared. It does not establish the field accuracy, calibration, safety or operational suitability of a real corrosion-detection model.

## 2. Evaluation questions

The evaluation program is designed to examine whether:

1. Each target is assessed using evidence attributable to that target.
2. The system distinguishes `PRESENT`, `ABSENT` and `UNKNOWN`.
3. The system avoids treating “no detection” as proof of absence when coverage or detector capability is not established.
4. Target identity, evidence references and provenance are preserved.
5. Unresolved associations do not contaminate independent component results.
6. Inspection-level status applies the configured overall, primary and critical-primary association limits.
7. Model responses satisfy the required structural and semantic contract.
8. Failures can be reproduced, measured and categorized.
9. Prompt versions can be executed and compared under a controlled, repeatable setup.
10. Experiment configuration and results can be retained in machine-readable and human-readable reports.

## 3. Evaluation data design

### 3.1 Evaluation-case structure

Evaluation cases are JSON files under:

```text
data/evaluation/cases/
```

Each case separates three top-level concerns:

- `agent_input`: inspection data and target-evidence assignments supplied to the agent pipeline.
- `mock_responses`: deterministic raw model responses used by the V1 evaluation harness.
- `evaluator_data`: ground truth and expected outcomes used for evaluation.

The inspection object contains:

- Inspection identifier.
- Target components and their assessment metadata.
- Evidence records and provenance.
- Detection records and component-association information.

Target-evidence assignments identify which evidence is eligible for each target.

Evaluator data contains the ground-truth labels, expected component results, expected inspection status, association adjudications, expected execution outcomes and failure tags defined by the case contract.

### 3.2 Ground-truth isolation

Ground truth and expected evaluation outcomes must remain outside the agent's input. They are used by the evaluation process to assess outputs, not to construct prompts or supply model context.

The custom-inspection workflow follows the same boundary. It accepts inspection data and target-evidence assignments without requiring evaluation ground truth, `mock_responses` or evaluator data.

### 3.3 Evidence conditions represented

The evaluation design covers conditions such as:

- Positive corrosion evidence associated with the target.
- Adequately visible target with sufficient coverage and no corrosion finding.
- Inadequate visibility or insufficient evidence.
- Corrosion evidence associated with a nearby or different component.
- Unresolved component association.
- Missing or unverified coverage or detector capability.
- Multiple primary and supplementary targets.
- Target-specific evidence and provenance requirements.

The fixtures are synthetic. They are not a representative field dataset or an exhaustive corrosion-appearance taxonomy.

## 4. Component-level decision evaluation

The allowed component classifications are:

- `PRESENT`: visible corrosion is supported by sufficient, target-specific evidence.
- `ABSENT`: target visibility, inspection coverage and relevant detector capability are established, and no corrosion is observed on that target.
- `UNKNOWN`: available evidence or assessment conditions do not support a defensible definitive classification.

`UNKNOWN` is an explicit outcome, not a synonym for failure or physical corrosion presence.

The evaluation harness checks that:

- A positive classification has supporting target-specific evidence.
- An absent classification is not inferred solely from a missing detection.
- Insufficient visibility, coverage, capability or association does not silently become `ABSENT`.
- Evidence belonging to another component does not support the selected target.
- An unresolved association is not silently reassigned.
- An UNKNOWN result carries a valid reason from the project's defined `UnknownReason` enumeration.

The implemented reason values are defined in the source contract. They include `INSUFFICIENT_VISIBILITY`, `INSUFFICIENT_COVERAGE`, `CAPABILITY_UNVERIFIED`, `ASSOCIATION_UNRESOLVED`, `INSUFFICIENT_EVIDENCE` and `OTHER`.

## 5. Inspection-level association policy

The initial project policy uses provisional thresholds for unresolved component associations. They are engineering assumptions for this simulated project, not industry standards.

Let:

- `N` = number of targets in the inspection scope.
- `U` = number of targets with unresolved component associations.
- `P` = number of primary targets.
- `U_p` = number of primary targets with unresolved associations.
- `U_c` = number of critical primary targets with unresolved associations.

The primary-target limit is independent of the overall limit. Supplementary targets cannot dilute primary-target failures. The zero-critical-primary-unresolved rule is an independent hard constraint.

### 5.1 Inspection statuses

- `ACCEPTED`: no unresolved associations and all applicable checks pass.
- `ACCEPTED_WITH_EXCEPTIONS`: unresolved associations exist, but all configured limits pass. Affected component results remain `UNKNOWN`.
- `REVIEW_REQUIRED`: an applicable limit is exceeded or another policy-defined review condition is triggered.

Aggregate status does not overwrite component-level results.

### 5.2 Boundary behaviour

The floor operation matters for small target counts. For example, when `N = 2`, the overall maximum is `floor(0.20 × 2) = 0`; one unresolved association therefore exceeds the limit.

The automated decision-policy tests cover the policy boundaries, including:

- No unresolved associations.
- Supplementary unresolved associations within the overall limit.
- Overall unresolved count exceeding the limit.
- Primary unresolved count exceeding its separate limit.
- A critical primary unresolved association.
- Small-denominator behaviour.

Unknown classifications caused by visibility, missing evidence or other reasons are tracked separately from unresolved component associations.

## 6. Metrics

The C++ evaluation engine is authoritative for evaluation metric calculations. Python orchestrates evaluation and presents the returned results; it does not independently reimplement the metrics.

### 6.1 Classification metrics

For eligible, adjudicated binary cases:

- **Precision:** \(TP / (TP + FP)\)
- **Recall:** \(TP / (TP + FN)\)
- **F1:** \(2 \times precision \times recall / (precision + recall)\), when defined.
- **False-positive rate:** \(FP / (FP + TN)\)

The confusion matrix and denominators are reported. `UNKNOWN` is not silently treated as `ABSENT`; unknown outcomes are reported separately.

### 6.2 Output and reliability metrics

The V1 evaluation output includes:

- **Schema compliance:** responses passing structural response-contract validation.
- **Semantic compliance:** responses passing the relevant semantic and cross-field checks.
- **Target-association accuracy:** adjudicated associations matching the expected component association.
- **Scope-violation rate:** out-of-scope evidence influencing a target result, where the metric denominator is applicable.
- **Unresolved-association rate:** unresolved associations relative to targets in scope.
- **Unknown rate:** component results classified as `UNKNOWN`.
- **Inspection-status accuracy:** aggregate inspection status matching the expected policy result.

Reports retain metric numerators and denominators. A zero denominator is represented as `N/A` rather than silently converted to zero.

The exact metric names and denominator definitions are those returned by the C++ evaluation engine and preserved by the reporting layer.

### 6.3 Metrics not established by V1

Latency distributions, token usage, model cost, retry rate, fallback rate and human-review rate are not meaningful performance measurements for the deterministic mock adapter unless explicitly simulated. V1 does not claim live-model performance for these dimensions.

## 7. Failure taxonomy

The initial evaluation taxonomy includes:

1. `MISSED_DEFECT` — a defect exists on the target but the system returns no positive finding.
2. `FALSE_POSITIVE` — corrosion is reported where ground truth does not support it.
3. `SCOPE_VIOLATION` — evidence from another or out-of-scope component influences the target result.
4. `INCORRECT_ASSOCIATION` — a finding is assigned to the wrong component.
5. `ASSOCIATION_UNRESOLVED` — evidence cannot be reliably attributed to a component.
6. `INSUFFICIENT_EVIDENCE` — evidence, visibility or coverage is insufficient for a definitive result.
7. `CAPABILITY_GAP` — relevant detector capability is not established or fails in the test.
8. `INSTRUCTION_DRIFT` — output does not follow task or policy instructions.
9. `FORMAT_NONCOMPLIANCE` — output is malformed or violates the response contract.
10. `EVIDENCE_PROVENANCE_FAILURE` — evidence reference or source is missing, invalid or incorrectly represented.
11. `UNSUPPORTED_INFERENCE` — a condition or operational conclusion is claimed without permitted evidence.
12. `AGGREGATION_POLICY_FAILURE` — inspection-level status does not apply the configured thresholds correctly.

A case may carry multiple failure tags. Where possible, a failure should be associated with the pipeline stage where it originated.

## 8. Prompt comparison methodology

### 8.1 Prompt versions

V1 includes two prompt versions:

- **B1:** baseline prompt.
- **C1:** candidate prompt with a stricter response-format and evidence-reference contract.

B1 remains the default prompt version unless a different version is explicitly selected.

### 8.2 Controlled paired execution

The prompt-comparison workflow executes B1 and C1 against the same evaluation cases and fixture response configuration. It records the execution results for both arms and passes both result sets through the existing C++ evaluation engine.

The paired comparison examines aggregate metrics and per-case outcomes. It retains numerators and denominators rather than comparing only rounded percentages.

The workflow is designed to prevent unrelated changes in the evaluation set or execution setup from being mistaken for a prompt effect.

### 8.3 Reproducible experiment reports

The comparison workflow writes JSON and Markdown artifacts under:

```text
reports/experiments/
```

Both artifacts use the same experiment ID. The report records:

- Experiment ID, UTC creation time and completion status.
- Objective and hypothesis.
- Baseline and candidate prompt identifiers.
- Evaluation case IDs and dataset SHA-256 fingerprint.
- B1 and C1 prompt SHA-256 hashes.
- Model adapter and response-source configuration.
- Validator and decision-policy implementation metadata.
- Evaluation engine identification.
- Aggregate metric values, numerators and denominators.
- Per-case comparison results.
- Summary of changed and unchanged cases.
- Limitations and conclusion.

The JSON artifact supports machine processing. The Markdown artifact provides a human-readable experiment record.

## 9. V1 B1/C1 experiment interpretation

The V1 comparison infrastructure has been exercised using the deterministic `MockModelAdapter`. That adapter returns fixed fixture responses independently of the prompt text.

In the recorded V1 experiment:

- Ten evaluation cases were compared.
- All ten paired case outcomes were unchanged.
- Aggregate results were identical between B1 and C1.
- The experiment report preserved metric values, denominators, prompt hashes and dataset fingerprint.

The recorded aggregate values included:

| Metric | Result |
|---|---:|
| Precision | 100% (5/5) |
| Recall | 100% (5/5) |
| F1 | 100% (10/10) |
| False-positive rate | 0% (0/3) |
| Unknown rate | 42.86% (6/14) |
| Schema compliance | 100% (13/13) |
| Semantic compliance | 100% (13/13) |
| Target-association accuracy | 100% (5/5) |
| Scope-violation rate | N/A (0/0) |
| Unresolved-association rate | 14.29% (2/14) |
| Inspection-status accuracy | 100% (4/4) |

These are results from the synthetic fixture and mock-response experiment only.

**Conclusion:** no prompt-quality improvement can be established from this experiment. B1 and C1 produced identical results because the mock adapter does not condition its responses on prompt content. The experiment validates the comparison, evaluation and reporting infrastructure, not actual prompt effectiveness or model behaviour.

The dataset is small and synthetic. The reported percentages must not be generalized to real inspection conditions.

## 10. Experimental controls

For each future prompt or pipeline experiment:

1. State a hypothesis and identify the failure mode the change is intended to reduce.
2. Record the dataset, prompt, model/adapter, validator and policy configuration.
3. Use the same controlled evaluation set for baseline and candidate comparisons, or document the experimental design.
4. Inspect changed cases and regressions, not only aggregate metrics.
5. Preserve results even when a candidate performs worse.
6. Do not change evaluation labels to make a candidate appear successful. Ground-truth changes require documented adjudication.
7. If stochastic model inference is introduced, record sampling settings and repeat runs where appropriate.
8. Keep a holdout set separate from prompt-development examples where feasible.

## 11. V1 harness acceptance criteria

The V1 evaluation harness is considered implemented when:

- Evaluation cases have stable identifiers and explicit expected outcomes.
- Ground truth is separated from agent input.
- Decision-policy categories and threshold boundaries are represented in automated tests.
- Component-level `UNKNOWN` outcomes are preserved independently of aggregate inspection status.
- Findings from one component cannot be silently attributed to another.
- Structural and semantic response checks are exercised.
- Metric denominators and undefined cases are reported transparently.
- The deterministic fixture evaluation can be run reproducibly.
- B1 and C1 can be executed and compared on the same evaluation cases.
- JSON and Markdown experiment artifacts can be generated.

These are software-harness acceptance criteria, not evidence that a classifier is ready for field deployment.

## 12. Limitations and future work

V1 uses a small synthetic dataset and deterministic mock responses. It cannot establish:

- Real-world corrosion-detection accuracy.
- Detector calibration or suitability across materials and environmental conditions.
- Generalization to field images or unseen inspection scenarios.
- Operational safety or engineering fitness.
- Real model prompt effectiveness.

Future work may add permitted image datasets, human-adjudicated labels, actual CV/OCR/VLM outputs, statistical uncertainty estimates and a more detailed risk-based policy. Such additions require separate design, validation and evaluation. Any policy-threshold change must be versioned and justified by evidence and intended use.

---

**PromptBench-CV V1 — Evaluation Plan**
