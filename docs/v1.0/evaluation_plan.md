
# PromptBench-CV — Evaluation Plan

**Project:** Prompt Evaluation & Reliability Engineering Harness for CV/LLM Pipelines
**Version:** 0.1

## 1. Purpose

This document defines how PromptBench-CV will evaluate the initial task, **Visible Corrosion Evidence Classification**, 
and how it will compare prompt/system versions reproducibly.

The initial evaluation uses deterministic fixtures and mock model responses. This isolates task definitions, prompt behavior, 
output validation, and decision-policy logic from external model variability. Real model or image integration may be added later as a separately identified experiment.

## 2. Evaluation questions

The initial test program should answer:

1. Does the system classify each target using only evidence attributable to that target?
2. Does it distinguish `PRESENT`, `ABSENT`, and `UNKNOWN` correctly?
3. Does it avoid treating “no detection” as proof of absence when coverage or detector capability is unverified?
4. Does it preserve target identity and evidence provenance?
5. Does it handle unresolved associations without contaminating other component results?
6. Does the inspection-level status correctly enforce overall, primary, and critical-primary limits?
7. Does the output conform to the required schema and semantic invariants?
8. Are failures reproducible, measurable, and categorized?

## 3. Evaluation data design

### 3.1 Test-case record

Each test case should include, at minimum:

- `case_id`: stable unique identifier.
- `inspection_id`: identifier for the inspection request.
- `targets`: target identifiers and their roles (`primary`, `supplementary`) and criticality.
- `target_component_id`: target being evaluated when using a single-target case.
- `evidence`: image reference or deterministic evidence fixture, quality/visibility information, observations, and provenance.
- `detections`: detected defect type, component association, association status, and evidence reference.
- `coverage_status`: whether the target inspection coverage is established.
- `detector_capability`: whether the detector is validated for the relevant appearance/condition in the test fixture.
- `ground_truth`: annotated target condition for evaluation, separate from model input where appropriate.
- `expected_component_classification`: expected `PRESENT`, `ABSENT`, or `UNKNOWN`.
- `expected_unknown_reason`: reason code where applicable.
- `expected_inspection_status`: expected aggregate status for multi-target cases.
- `failure_tags`: one or more expected failure categories.

Ground truth must be separate from the evidence presented to the model. Do not leak expected labels into the prompt input.

### 3.2 Initial evidence conditions

Include representative cases for:

- Clear visible corrosion on the specified target.
- Adequately visible target with no corrosion and sufficient coverage.
- Blur, low resolution, poor lighting, or occlusion that prevents assessment.
- Corrosion on a nearby component while the target is visible and separately assessable.
- Corrosion on a nearby component while the target is obscured.
- Detection assigned to the wrong component.
- No detection when detector coverage or capability is not established.
- Different corrosion appearances, including the illustrative iron-corrosion and copper-patina examples, 
  without claiming that the fixture defines an exhaustive taxonomy.
- Multiple primary and supplementary targets in one inspection.
- Missing, conflicting, or ambiguous component identifiers.

## 4. Initial decision-policy test matrix

| Case | Evidence condition | Expected target result | Reason |
|---|---|---|---|
| TC-001 | Corrosion visibly supported on target with adequate evidence | `PRESENT` | Positive target-specific evidence |
| TC-002 | Target adequately visible, sufficient coverage and suitable detector; no corrosion observed | `ABSENT` | Defensible negative finding |
| TC-003 | Target severely blurred | `UNKNOWN` | `IMAGE_BLUR` / insufficient evidence |
| TC-004 | Target is obscured | `UNKNOWN` | `TARGET_OBSCURED` |
| TC-005 | Nearby component has corrosion; target is adequately visible and independently assessed with sufficient coverage and no corrosion | `ABSENT` | 
Nearby finding is outside target scope |
| TC-006 | Nearby component has corrosion; target is obscured | `UNKNOWN` | Target condition cannot be established |
| TC-007 | Detection association between target and another component is unresolved | `UNKNOWN` | `ASSOCIATION_UNRESOLVED` |
| TC-008 | No target detection supplied, but coverage or detector capability is unverified | `UNKNOWN` | No detection is not proof of absence |
| TC-009 | Finding is reliably associated with a different component; target coverage and assessment are complete | Target-specific result follows target evidence | 
Association remains component-specific |
| TC-010 | Finding is detected on target with traceable supporting evidence | `PRESENT` | Positive target-specific evidence |

The ground-truth condition and expected system output must be recorded separately. In particular, an `UNKNOWN` output does not assert that 
corrosion is physically present; it states that the available evidence does not support a defensible classification.

## 5. Aggregate association-policy tests

### 5.1 Provisional thresholds

Let `N` be total targets, `U` unresolved associations, `P` primary targets, `U_p` unresolved primary associations, and `U_c` unresolved critical primary associations.

- `U_max = floor(0.20 × N)`
- `U_p_max = floor(0.10 × P)`
- `U_c_max = 0`

The association policy passes only if `U <= U_max`, `U_p <= U_p_max`, and `U_c = 0`.

These values are configurable provisional project assumptions, not industry standards. Tests should verify both boundary and just-over-boundary behavior.

### 5.2 Required boundary cases

| Scenario | N | P | U | U_p | U_c | Expected inspection status |
|---|---:|---:|---:|---:|---:|---|
| No unresolved associations | 10 | 4 | 0 | 0 | 0 | `ACCEPTED` |
| Two supplementary unresolved, overall limit reached | 10 | 4 | 2 | 0 | 0 | `ACCEPTED_WITH_EXCEPTIONS` |
| Three unresolved, overall limit exceeded | 10 | 4 | 3 | 0 | 0 | `REVIEW_REQUIRED` |
| One of four primary unresolved | 10 | 4 | 1 | 1 | 0 | `REVIEW_REQUIRED` |
| One critical primary unresolved | 10 | 4 | 1 | 1 | 1 | `REVIEW_REQUIRED` |
| One unresolved out of two targets | 2 | 1 | 1 | 0 | 0 | `REVIEW_REQUIRED` |

The primary threshold is independent of the overall threshold. Supplementary-target results cannot dilute a primary-target failure. 
Any affected component remains `UNKNOWN`, regardless of the aggregate inspection status.

### 5.3 Rounding behavior

The initial maximum counts use the floor function. For example, with two targets, `floor(0.20 × 2) = 0`; therefore one unresolved 
association exceeds the overall limit. Tests must explicitly cover small denominators and integer-boundary behavior.

### 5.4 Separate unknown reasons

The unresolved-association ratio counts unresolved **component associations** only. Unknown classifications caused by image quality, 
missing evidence, or other reasons must be counted separately until a separate policy is defined for them. Evaluation reports should break down unknowns by reason.

## 6. Metrics

### 6.1 Classification metrics

For eligible, adjudicated cases where a definitive binary condition is expected, calculate:

- **Precision:** `TP / (TP + FP)` — proportion of predicted positive findings that are true positives.
- **Recall:** `TP / (TP + FN)` — proportion of actual positive findings detected.
- **F1:** `2 × precision × recall / (precision + recall)` when the denominator is non-zero.
- **False-positive rate:** `FP / (FP + TN)`.

Report the confusion matrix and denominators. Do not silently treat `UNKNOWN` as `ABSENT`. Report abstention/unknown rate separately, 
and stratify by unknown reason. For multi-class reporting, provide per-class precision/recall/F1 and clearly state the averaging method.

### 6.2 Output and reliability metrics

- **Schema compliance:** responses passing structural schema validation divided by responses evaluated.
- **Semantic compliance:** responses passing cross-field and business invariants divided by responses evaluated.
- **Target-association accuracy:** evaluated findings whose component association matches ground truth divided by findings with adjudicated associations.
- **Scope-violation rate:** cases where out-of-scope evidence influences a target result divided by applicable test cases.
- **Unresolved-association rate:** unresolved associations divided by targets in scope; also report raw counts and primary/critical breakdowns.
- **Unknown rate:** component results classified as `UNKNOWN` divided by component results evaluated, with reason breakdown.
- **Inspection-status accuracy:** aggregate status matching the expected policy result divided by multi-target inspection cases.

When a live model or service is introduced, additionally record latency (including p50/p95/p99 where sample size supports it), model calls, 
token usage, estimated cost per completed task, retry rate, fallback rate, and human-review rate. These are not meaningful for deterministic 
mock fixtures unless explicitly simulated.

### 6.3 Metric interpretation safeguards

- Always publish numerator, denominator, and test-set size.
- A zero denominator must be reported as not applicable/undefined, not silently converted to zero.
- Do not claim performance improvement from a changed prompt unless the comparison uses the same controlled evaluation set and configuration, 
  or a documented experimental design.
- Keep a holdout test set separate from prompt development examples where feasible.
- Small synthetic datasets demonstrate behavior and test logic; they do not establish field performance or statistical generalization.

## 7. Failure taxonomy

Initial categories:

1. `MISSED_DEFECT` — defect exists on target but the system returns no positive finding.
2. `FALSE_POSITIVE` — system reports corrosion where ground truth does not support it.
3. `SCOPE_VIOLATION` — evidence from a different or out-of-scope component influences the target result.
4. `INCORRECT_ASSOCIATION` — a finding is assigned to the wrong component.
5. `ASSOCIATION_UNRESOLVED` — evidence cannot be reliably attributed to a component.
6. `INSUFFICIENT_EVIDENCE` — image, visibility, or coverage is insufficient for a definitive result.
7. `CAPABILITY_GAP` — detector capability for the relevant visual appearance is not established or fails in the test.
8. `INSTRUCTION_DRIFT` — output does not follow the task or policy instructions.
9. `FORMAT_NONCOMPLIANCE` — output is malformed or violates the schema.
10. `EVIDENCE_PROVENANCE_FAILURE` — evidence reference or source is missing, invalid, or incorrectly represented.
11. `UNSUPPORTED_INFERENCE` — system claims a condition or operational conclusion not supported by permitted evidence.
12. `AGGREGATION_POLICY_FAILURE` — inspection-level status does not correctly apply the configured thresholds.

A single case may have multiple failure tags. Where possible, record the pipeline stage at which the failure originated 
(input, CV/detection, evidence preparation, association, prompt/model, validation, aggregation, or reporting).

## 8. Experimental method

For each prompt or pipeline experiment:

1. State a hypothesis and the specific failure it is intended to reduce.
2. Record dataset version, prompt version, model/configuration (if applicable), validator version, and policy configuration.
3. Run the baseline on the fixed evaluation set.
4. Run the candidate under the same conditions.
5. Compare metrics and inspect changed cases, including regressions.
6. Categorize failures and record representative examples using synthetic/permitted data.
7. Retain results even when the candidate performs worse.
8. Do not change the evaluation labels to make a candidate appear successful; revise ground truth only through a documented adjudication process.

For deterministic mock runs, repeated executions should produce the same outputs. If stochastic model inference is added, 
record sampling settings and repeat runs where appropriate to characterize variability.

## 9. Initial acceptance criteria for the harness

The first evaluation-harness milestone is complete when:

- Test cases have stable identifiers and explicit expected component labels.
- Ground truth is separate from model input.
- At least one test exists for each initial decision-policy category.
- Overall, primary, and critical-primary threshold boundaries are covered by automated tests.
- Component-level `UNKNOWN` results are preserved when aggregate status is accepted with exceptions.
- Findings from one component cannot be silently attributed to another.
- Schema and semantic validation failures are separately reported.
- Metrics are calculated with transparent denominators and documented handling of `UNKNOWN`.
- A reproducible baseline report can be generated from the deterministic fixtures.

These are harness acceptance criteria, not claims that the classifier is ready for field deployment.

## 10. Limitations and future work

The initial dataset will be synthetic and small. It cannot establish real-world corrosion-detection accuracy, detector calibration, 
suitability across materials and environmental conditions, or safety. Future work may add permitted image datasets, 
human-adjudicated labels, real CV/OCR/VLM outputs, statistical uncertainty estimates, and a more detailed risk-based policy. 
Any change to thresholds must be versioned and justified by evidence and intended use.

