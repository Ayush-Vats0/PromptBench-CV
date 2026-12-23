# PromptBench-CV — Evaluation Plan

**Project:** PromptBench-CV
**Version:** 1.1
**Status:** Final V1 evaluation plan

## 1. Purpose

This document defines the evaluation approach for PromptBench-CV V1. It covers the synthetic evaluation dataset, component and inspection-level decision checks,
output validation, metrics, failure analysis, and controlled prompt comparison.

V1 uses deterministic evaluation fixtures and mock model responses. This isolates the application contracts, pipeline orchestration, validation, decision policy,
evaluation engine, and reporting workflow from external model variability.

The evaluation harness demonstrates how a system can be tested and compared. It does not establish the field accuracy, calibration, safety, or
operational suitability of a real corrosion-detection model.

## 2. Evaluation Questions

The evaluation program is designed to examine whether:

1. Each target is assessed using evidence attributable to that target.
2. The system distinguishes `PRESENT`, `ABSENT`, and `UNKNOWN`.
3. The system avoids treating "no detection" as proof of absence when coverage or detector capability is not established.
4. Target identity, evidence references, and provenance are preserved.
5. Unresolved associations do not contaminate independent component results.
6. Inspection-level status applies the configured overall, primary, and critical-primary association limits.
7. Model responses satisfy the required structural and semantic contract.
8. Failures can be reproduced, measured, and categorized.
9. Prompt versions can be executed and compared under a controlled, repeatable setup.
10. Experiment configuration and results can be retained in machine-readable and human-readable reports.

## 3. Evaluation Data Design

### 3.1 Evaluation-Case Structure

Evaluation cases are JSON files under:

```text
data/evaluation/cases/
```

Each case separates three top-level concerns:

- `agent_input`: Inspection data and target-evidence assignments supplied to the agent pipeline.
- `mock_responses`: Deterministic raw model responses used by the V1 evaluation harness.
- `evaluator_data`: Ground truth and expected outcomes used for evaluation.

The inspection object contains:

- Inspection identifier.
- Target components and their assessment metadata.
- Evidence records and provenance.
- Detection records and component-association information.

Target-evidence assignments identify which evidence is eligible for each target.

Evaluator data contains the ground-truth labels, expected component results, expected inspection status, association adjudications, expected execution outcomes,
and failure tags defined by the case contract.

### 3.2 Ground-Truth Isolation

Ground truth and expected evaluation outcomes must remain outside the agent's input. They are used by the evaluation process to assess outputs,
not to construct prompts or supply model context.

The custom-inspection workflow follows the same boundary. It accepts inspection data and target-evidence assignments without requiring evaluation ground truth,
`mock_responses`, or evaluator data.

### 3.3 Evidence Conditions Represented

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

## 4. Component-Level Decision Evaluation

The allowed component classifications are:

- `PRESENT`: Visible corrosion is supported by sufficient, target-specific evidence.
- `ABSENT`: Target visibility, inspection coverage, and relevant detector capability are established, and no corrosion is observed on that target.
- `UNKNOWN`: Available evidence or assessment conditions do not support a defensible definitive classification.

`UNKNOWN` is an explicit outcome, not a synonym for failure or physical corrosion presence.

The evaluation harness checks that:

- A positive classification has supporting target-specific evidence.
- An absent classification is not inferred solely from a missing detection.
- Insufficient visibility, coverage, capability, or association does not silently become `ABSENT`.
- Evidence belonging to another component does not support the selected target.
- An unresolved association is not silently reassigned.
- An `UNKNOWN` result carries a valid reason from the project's defined `UnknownReason` enumeration.

The implemented reason values are defined in the source contract. They include:

- `INSUFFICIENT_VISIBILITY`
- `INSUFFICIENT_COVERAGE`
- `CAPABILITY_UNVERIFIED`
- `ASSOCIATION_UNRESOLVED`
- `INSUFFICIENT_EVIDENCE`
- `OTHER`

## 5. Inspection-Level Association Policy

The initial project policy uses provisional thresholds for unresolved component associations. They are engineering assumptions for this simulated project,
not industry standards.

Let:

- `N` = number of targets in the inspection scope.
- `U` = number of targets with unresolved component associations.
- `P` = number of primary targets.
- `U_p` = number of primary targets with unresolved associations.
- `U_c` = number of critical primary targets with unresolved associations.

Provisional Unresolved-Target Limits:

The inspection-level decision policy applies three limits to unresolved target associations:

- Overall unresolved-target limit: A maximum of 20% of all targets may remain unresolved.
- Primary unresolved-target limit: A maximum of 10% of primary targets may remain unresolved.
- Critical primary unresolved-target limit: No critical primary target may remain unresolved.

The limits are calculated as follows:
 __________________________________________________________________________________________________________________________________________________
|                     Limit	                    |                                         Calculation                                          |
|___________________________________________________|______________________________________________________________________________________________|
|      Maximum overall unresolved targets	    |    20% of the total number of targets, rounded down to the nearest whole number.             |
|      Maximum unresolved primary targets	    |    10% of the total number of primary targets, rounded down to the nearest whole number.     |
|      Maximum unresolved critical primary targets  |    Zero.                                                                                     |
|__________________________________________________________________________________________________________________________________________________|

All three limits must be satisfied for an inspection to pass the unresolved-target policy.

The association policy passes only when all three conditions hold:

- `U <= U_max`
- `U_p <= U_p_max`
- `U_c = 0`

The primary-target limit is independent of the overall limit. Supplementary targets cannot dilute primary-target failures.
The zero-critical-primary-unresolved rule is an independent hard constraint.

### 5.1 Inspection Statuses

- `ACCEPTED`: No unresolved associations and all applicable checks pass.
- `ACCEPTED_WITH_EXCEPTIONS`: Unresolved associations exist, but all configured limits pass. Affected component results remain `UNKNOWN`.
- `REVIEW_REQUIRED`: An applicable limit is exceeded or another policy-defined review condition is triggered.

Aggregate status does not overwrite component-level results.

### 5.2 Boundary Behaviour

The floor operation matters for small target counts. For example, when `N = 2`, the overall maximum is:

Effect of Rounding Down for Small Target Counts:

The limits use rounding down to ensure that fractional target counts are never treated as permitted unresolved targets.

For example, consider an inspection containing only two targets:
- Total targets: 2
- Overall unresolved-target allowance: 20% of 2 = 0.4
- After rounding down: 0 unresolved targets permitted

Therefore, neither target may remain unresolved.

This is important for small inspections because permitting even one unresolved target could exceed the intended 20% overall threshold.

The same rounding rule applies to the primary unresolved-target limit. For example, if an inspection contains five primary targets,
10% of five is 0.5, which rounds down to zero. Consequently, no primary target may remain unresolved.

One unresolved association therefore exceeds the overall limit.

The automated decision-policy tests cover the policy boundaries, including:

- No unresolved associations.
- Supplementary unresolved associations within the overall limit.
- Overall unresolved count exceeding the limit.
- Primary unresolved count exceeding its separate limit.
- A critical primary unresolved association.
- Small-denominator behaviour.

Unknown classifications caused by visibility, missing evidence, or other reasons are tracked separately from unresolved component associations.

### 5.3 Association-Counting Behaviour

The policy counts unique target component IDs affected by unresolved associations. Repeated unresolved detections involving the same target
do not increase the unresolved-target count multiple times.

An unresolved detection may identify more than one candidate component. Each candidate target is included in the affected-target set.

The policy evaluates the overall, primary, and critical-primary counts independently. A target may contribute to both the primary and
critical-primary counts when it is a critical primary target.

## 6. Metrics

The C++ evaluation engine is authoritative for evaluation metric calculations. Python orchestrates evaluation and presents the returned results;
it does not independently reimplement the metrics.

### 6.1 Classification Metrics

Binary classification metrics are calculated for eligible, adjudicated cases where a definitive classification is expected.

The confusion matrix uses:

- `TP`: Predicted `PRESENT`, ground truth indicates corrosion.
- `FP`: Predicted `PRESENT`, ground truth indicates no corrosion.
- `TN`: Predicted `ABSENT`, ground truth indicates no corrosion.
- `FN`: Predicted `ABSENT`, ground truth indicates corrosion.

Component-Level Classification Metrics:

The following metrics measure the accuracy of the agent's binary corrosion classification.

- Precision: Measures how many components classified as having corrosion actually have corrosion.

Calculation:

True Positives / (True Positives + False Positives)

- Recall: Measures how many components that actually have corrosion are correctly identified by the agent.

Calculation:

True Positives / (True Positives + False Negatives)

- F1 Score: Combines precision and recall into a single metric, balancing correct corrosion identification against false detections and missed detections.

Calculation:

2 × True Positives / (2 × True Positives + False Positives + False Negatives)

- False-Positive Rate: Measures how frequently components without corrosion are incorrectly classified as having corrosion.

Calculation:

False Positives / (False Positives + True Negatives)

Classification terminology:
 ________________________________________________________________________________________________________
|                       |                                                                                |
|       Term	        |                                  Meaning                                       |
|_______________________|________________________________________________________________________________|
|  True Positive	|       Corrosion exists, and the agent correctly identifies it.                 |
|  False Positive	|       Corrosion does not exist, but the agent reports it.                      |
|  True Negative	|       Corrosion does not exist, and the agent correctly identifies its absence |
|  False Negative	|       Corrosion exists, but the agent fails to identify it.                    |
|_______________________|________________________________________________________________________________|

Metric applicability: These four metrics apply only to definitive binary classifications.
Results classified as UNKNOWN are excluded from the binary confusion-matrix calculations.
They are treated as abstentions and measured separately through the unknown rate.

If a metric's denominator is zero, its result is reported as N/A rather than zero.

The evaluation engine excludes cases where a definitive classification was not expected from binary classification metrics.

`UNKNOWN` is treated as an abstention, not as `PRESENT` or `ABSENT`. An `UNKNOWN` result is therefore excluded from the binary confusion matrix,
but it remains included in the separate unknown-rate calculation.

The confusion matrix, metric numerators, denominators, and the number of evaluated and excluded cases are retained in the evaluation results.

### 6.2 Output and Reliability Metrics

The V1 evaluation output includes the following metrics.

| Metric | Numerator | Denominator |
|---|---|---|
| Schema compliance | Responses passing structural response-contract validation | Responses evaluated for schema compliance |
| Semantic compliance | Responses passing semantic and cross-field validation | Responses evaluated for semantic compliance |
| Target-association accuracy | Adjudicated findings with correct component association | Findings with adjudicated associations |
| Scope-violation rate | Applicable cases with a scope violation | Cases where scope checking is applicable |
| Unresolved-association rate | Unique unresolved target associations | Total targets in scope |
| Unknown rate | Component results classified as `UNKNOWN` | Component results evaluated |
| Inspection-status accuracy | Inspection statuses matching the expected policy result | Inspection-status comparisons performed |

The metrics have distinct evaluation populations:

- Schema and semantic compliance are response-level metrics. Targets rejected before model invocation do not create artificial model-response observations.
- Target-association accuracy includes only adjudicated associations.
- Scope-violation rate excludes observations where the scope check is not applicable.
- Unresolved-association rate counts unique unresolved target associations.
- Unknown rate includes all evaluated component results, including those excluded from binary classification metrics.
- Inspection-status accuracy is calculated from inspection-level comparisons with an expected status.

The C++ evaluation engine retains the numerator and denominator for each metric. A zero denominator is represented as `N/A`, not silently converted to zero.

### 6.3 Metric Interpretation Safeguards

- Always publish metric numerators, denominators, and evaluation-set size.
- A zero denominator must be reported as not applicable or undefined.
- Do not silently treat `UNKNOWN` as `ABSENT`.
- Do not claim performance improvement from a changed prompt unless the comparison uses the same controlled evaluation set and configuration,
  or a documented experimental design.
- Keep a holdout set separate from prompt-development examples where feasible.
- Small synthetic datasets demonstrate software behaviour and test logic; they do not establish field performance or statistical generalization.

### 6.4 Metrics Not Established by V1

Latency distributions, token usage, model cost, retry rate, fallback rate, and human-review rate are not meaningful performance measurements for the
deterministic mock adapter unless explicitly simulated.

V1 does not claim live-model performance for these dimensions.

The scope-violation metric is supported by the C++ evaluation engine. However, the current V1 evaluation runner marks its scope checks as not applicable.
Consequently, the recorded `N/A (0/0)` is not evidence of a measured zero scope-violation rate.

## 7. Failure Taxonomy

The initial evaluation taxonomy includes:

1. `MISSED_DEFECT` — A defect exists on the target but the system returns no positive finding.
2. `FALSE_POSITIVE` — Corrosion is reported where ground truth does not support it.
3. `SCOPE_VIOLATION` — Evidence from another or out-of-scope component influences the target result.
4. `INCORRECT_ASSOCIATION` — A finding is assigned to the wrong component.
5. `ASSOCIATION_UNRESOLVED` — Evidence cannot be reliably attributed to a component.
6. `INSUFFICIENT_EVIDENCE` — Evidence, visibility, or coverage is insufficient for a definitive result.
7. `CAPABILITY_GAP` — Relevant detector capability is not established or fails in the test.
8. `INSTRUCTION_DRIFT` — Output does not follow task or policy instructions.
9. `FORMAT_NONCOMPLIANCE` — Output is malformed or violates the response contract.
10. `EVIDENCE_PROVENANCE_FAILURE` — Evidence reference or source is missing, invalid, or incorrectly represented.
11. `UNSUPPORTED_INFERENCE` — A condition or operational conclusion is claimed without permitted evidence.
12. `AGGREGATION_POLICY_FAILURE` — Inspection-level status does not apply the configured thresholds correctly.

A case may carry multiple failure tags. Where possible, a failure should be associated with the pipeline stage where it originated.

## 8. Prompt Comparison Methodology

### 8.1 Prompt Versions

V1 includes two prompt versions:

- **B1:** Baseline prompt.
- **C1:** Candidate prompt with a stricter response-format and evidence-reference contract.

B1 remains the default prompt version unless a different version is explicitly selected.

### 8.2 Controlled Paired Execution

The prompt-comparison workflow executes B1 and C1 against the same evaluation cases and fixture-response configuration.

It records the execution results for both arms and passes both result sets through the existing C++ evaluation engine.

The paired comparison examines aggregate metrics and per-case outcomes. It retains numerators and denominators rather than comparing only rounded percentages.

The workflow is designed to prevent unrelated changes in the evaluation set or execution setup from being mistaken for a prompt effect.

### 8.3 Reproducible Experiment Reports

The comparison workflow writes JSON and Markdown artifacts under:

```text
reports/experiments/
```

Both artifacts use the same experiment ID.

The report records:

- Experiment ID, UTC creation time, and completion status.
- Objective and hypothesis.
- Baseline and candidate prompt identifiers.
- Evaluation case IDs and dataset SHA-256 fingerprint.
- B1 and C1 prompt SHA-256 hashes.
- Model adapter and response-source configuration.
- Validator and decision-policy implementation metadata.
- Evaluation engine identification.
- Aggregate metric values, numerators, and denominators.
- Per-case comparison results.
- Summary of changed and unchanged cases.
- Limitations and conclusion.

The JSON artifact supports machine processing. The Markdown artifact provides a human-readable experiment record.

## 9. V1 B1/C1 Experiment Interpretation

The V1 comparison infrastructure has been exercised using the deterministic `MockModelAdapter`. That adapter returns fixed fixture responses
independently of the prompt text.

In the recorded V1 experiment:

- Ten evaluation cases were compared.
- All ten paired case outcomes were unchanged.
- Aggregate results were identical between B1 and C1.
- The experiment report preserved metric values, denominators, prompt hashes, and dataset fingerprint.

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

**Conclusion:** No prompt-quality improvement can be established from this experiment. B1 and C1 produced identical results because the mock
adapter does not condition its responses on prompt content.

The experiment validates the comparison, evaluation, and reporting infrastructure, not actual prompt effectiveness or model behaviour.

The dataset is small and synthetic. The reported percentages must not be generalized to real inspection conditions.

## 10. Experimental Controls

For each future prompt or pipeline experiment:

1. State a hypothesis and identify the failure mode the change is intended to reduce.
2. Record the dataset, prompt, model/adapter, validator, and policy configuration.
3. Use the same controlled evaluation set for baseline and candidate comparisons, or document the experimental design.
4. Inspect changed cases and regressions, not only aggregate metrics.
5. Preserve results even when a candidate performs worse.
6. Do not change evaluation labels to make a candidate appear successful. Ground-truth changes require documented adjudication.
7. If stochastic model inference is introduced, record sampling settings and repeat runs where appropriate.
8. Keep a holdout set separate from prompt-development examples where feasible.

## 11. V1 Harness Acceptance Criteria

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

## 12. Limitations and Future Work

V1 uses a small synthetic dataset and deterministic mock responses. It cannot establish:

- Real-world corrosion-detection accuracy.
- Detector calibration or suitability across materials and environmental conditions.
- Generalization to field images or unseen inspection scenarios.
- Operational safety or engineering fitness.
- Real model prompt effectiveness.

Future work may add permitted image datasets, human-adjudicated labels, actual CV/OCR/VLM outputs, statistical uncertainty estimates,
and a more detailed risk-based policy.

Such additions require separate design, validation, and evaluation. Any policy-threshold change must be versioned and justified by evidence and intended use.
