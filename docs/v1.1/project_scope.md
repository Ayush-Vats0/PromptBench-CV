# PromptBench-CV — Project Scope

**Project:** Prompt Evaluation & Reliability Engineering Harness for CV/LLM Pipelines
**Project name:** PromptBench-CV
**Documentation version:** 1.1
**Implementation baseline:** V1
**Status:** Functional scope complete; documentation and release preparation in progress.

## 1. Purpose

PromptBench-CV is a reproducible evaluation and reliability-testing harness for structured outputs in computer-vision (CV), optical-character-recognition (OCR),
vision-language-model (VLM), and large-language-model (LLM) workflows.

V1 implements a simulated tower-inspection workflow. Given prepared evidence about identified tower components,
the system evaluates whether the evidence supports a visible corrosion finding for each specified target.
The project focuses on evidence handling, target association, structured-output validation, decision policy,
evaluation, prompt comparison, and reproducible reporting.

PromptBench-CV is not an official inspection system and does not implement any tower operator's inspection standard.

The central engineering principle is that a prompt is one component of a measurable, versioned, validated software system.
A plausible model response is not, by itself, proof that the underlying physical condition is true.

## 2. Use Case and Decision

**Task 001 — Visible Corrosion Evidence Classification**

For each specified target component, determine whether the supplied evidence supports a visible corrosion finding.

Allowed component-level classifications:

- `PRESENT`: Visible corrosion is supported by sufficient, target-specific evidence.
- `ABSENT`: The target has sufficient visibility and inspection coverage, the detection process is suitable and sufficiently
   reliable for the relevant corrosion appearance, and no corrosion is observed on that target.
- `UNKNOWN`: Available evidence is insufficient, target visibility or coverage is inadequate, target association is unresolved, or another
   defined condition prevents a defensible classification.

`ABSENT` means that the defined inspection process found no corrosion under adequate evidence and coverage conditions.
It must not be used as a synonym for "no detection was returned" when coverage or detector reliability is not established.

The classifier must not infer hidden corrosion, structural integrity, load capacity, safety, repair urgency, or maintenance action from the supplied evidence.

## 3. V1 Scope

### 3.1 Implemented in V1

1. Define inspection inputs, target identities, evidence references, classifications, decision policies, and output contracts.
2. Maintain versioned prompt templates, including baseline B1 and candidate C1.
3. Use deterministic fixtures and a mock model adapter for reproducible execution without paid model calls.
4. Validate inspection data and structured proposals through the Python/C++ pipeline.
5. Preserve target identity, finding-to-component association, evidence references, and provenance.
6. Apply C++ validation, decision-policy, and evaluation logic through the Python/C++ integration.
7. Evaluate labeled synthetic cases and report classification, compliance, uncertainty, association, and inspection-status metrics.
8. Execute controlled B1-versus-C1 prompt comparisons against the same evaluation cases.
9. Generate reproducible JSON and Markdown experiment reports containing experiment metadata, dataset and prompt hashes, aggregate metrics, and per-case comparisons.
10. Run a custom inspection from user-supplied JSON and a manually supplied mock proposal, without requiring evaluation ground truth.
11. Provide a terminal CLI for evaluation, case exploration, inspection-detail review, prompt comparison, and custom inspection.
12. Provide build and test automation through `build.sh`, alongside documented manual build and test commands.

### 3.2 Out of Scope for V1

- Training or fine-tuning a computer-vision or language model.
- Live image acquisition or live CV/OCR/VLM processing.
- Live LLM/VLM API integration or model-generated responses.
- A complete production tower-inspection platform, web service, database, or graphical application.
- Establishing or representing official tower-inspection, engineering, or safety standards.
- Making structural-safety, fitness-for-service, repair, or maintenance decisions.
- Using proprietary employer/client prompts, inspection images, records, or other NDA-protected information.
- Treating synthetic fixtures or mock responses as field-validated evidence.
- Adding frameworks or infrastructure dependencies without a defined V1 requirement.

### 3.3 Deferred Capabilities

Live model integration, real CV/OCR/VLM evidence sources, representative real-world datasets, and any operational deployment are future work.
They require separate design, permission, data-handling review, and validation. They are not part of the V1 completion claim.

## 4. Users and System Boundary

The project is an engineering prototype for developers and evaluators of CV/LLM pipelines. It accepts prepared inspection data and a structured proposal,
then produces component-level decisions and an inspection-level processing result. It does not own image capture, physical inspection, ground-truth adjudication,
or operational authorization.

V1 has the following responsibility split:

- **C++17 core:** Domain/environment contracts, inspection integrity validation, decision policy, and evaluation metrics.
- **Python:** Orchestration, prompt construction, model-adapter interface, mock adapter, evaluation-case loading, execution, experiment reporting, and CLI.
- **pybind11:** In-process Python/C++ integration.
- **JSON/JSONL:** Structured input, fixture, proposal, and report interchange.

The Python `ModelAdapter` interface defines the boundary for model invocation. V1 uses `MockModelAdapter`; its fixed responses do not interpret prompt text.
The custom inspection runner also accepts a manually supplied mock proposal. These mechanisms exercise the pipeline and integration contracts,
not actual model reasoning or prompt effectiveness.

Ground truth is evaluator-only. It must not enter agent input, prompt construction, model invocation, proposal content, or decision-policy input.

## 5. Target Identity, Scope, and Association Policy

### 5.1 Target Isolation

Every inspection request must identify its target component or set of target components. A finding may support a target's classification only when the
finding is reliably associated with that target.

### 5.2 Supplementary Targets

Primary and supplementary targets may be inspected in one image or in separate images. Joint processing is permitted, but each finding must retain an
explicit component identity and evidence reference. Findings from supplementary or nearby components must not be transferred to a primary
target merely because the components appear in the same image or request.

### 5.3 Association Uncertainty

If the system cannot reliably determine which target a finding belongs to, the affected component receives `UNKNOWN` and the association is recorded as unresolved.
The system must not silently reassign the finding or convert the uncertainty into `ABSENT` or `PRESENT`.

An unresolved association should not automatically invalidate all other independently verified components. The inspection-level policy determines whether the
request can be accepted with exceptions or requires review.

### 5.4 Detection Versus Physical Truth

"No defect detected" and "defect absence established" are different statements. An `ABSENT` classification requires adequate target visibility,
adequate inspection coverage, and a detection process suitable for the relevant defect appearance. Image visibility alone does not prove detector coverage
or correct component association.

## 6. Initial Aggregate Association Policy

The following thresholds are provisional, configurable assumptions for this simulated project. They are not industry standards and must be validated
against representative test cases before any operational use.

Let:

- `N` = number of targets in the inspection scope.
- `U` = number of targets with unresolved component associations.
- `P` = number of primary targets.
- `U_p` = number of primary targets with unresolved associations.
- `U_c` = number of critical primary targets with unresolved associations.

Initial limits:

- Overall unresolved limit: `U_max = floor(0.20 × N)`.
- Primary unresolved limit: `U_p_max = floor(0.10 × P)`.
- Critical primary unresolved limit: `U_c_max = 0`.

The inspection passes the association thresholds only if all three conditions hold:

- `U <= U_max`
- `U_p <= U_p_max`
- `U_c = 0`

The primary-target threshold is evaluated separately; supplementary targets cannot dilute primary-target failures.
The zero-critical-unresolved rule is an independent hard constraint.

### 6.1 Inspection-Level Statuses

- `ACCEPTED`: No unresolved associations and all applicable checks pass.
- `ACCEPTED_WITH_EXCEPTIONS`: One or more unresolved associations exist, but all overall, primary, and critical-primary limits pass.
   Affected component classifications remain `UNKNOWN`.
- `REVIEW_REQUIRED`: Any applicable unresolved-association limit is exceeded, or another policy-defined review condition is triggered.

These aggregate statuses do not overwrite component-level classifications. A request may contain valid results for some components and `UNKNOWN` for others
while receiving `REVIEW_REQUIRED` at the inspection level.

### 6.2 Scope of the Threshold

The formulas above govern unresolved **component associations**. They do not automatically count every `UNKNOWN` classification.
Image-quality failures, missing evidence, and other unknown reasons should be tracked separately and may receive their own acceptance rules in a later version.

## 7. Requirements

The original specification requirements remain the project-level requirements for Task 001:

| ID | Requirement |
|---|---|
| REQ-001 | The system shall classify corrosion evidence for one specified target component. |
| REQ-002 | The system shall return one of `PRESENT`, `ABSENT`, or `UNKNOWN` for each target. |
| REQ-003 | The system shall not use findings from nearby or out-of-scope components as evidence for the target. |
| REQ-004 | The system shall return `UNKNOWN` when target visibility or evidence is insufficient. |
| REQ-005 | The system shall return `ABSENT` only when target visibility, inspection coverage, and relevant detection capability are sufficient and no
corrosion is observed on the target. |

| REQ-006 | Every `PRESENT` classification shall include supporting target-specific evidence. |
| REQ-007 | Every `UNKNOWN` classification shall include a reason code or explanation. |
| REQ-008 | The system shall distinguish no defect detected from sufficient evidence to establish defect absence. |
| REQ-009 | The system shall not classify a target as `ABSENT` solely because no target-specific detection was supplied unless required coverage and
reliability conditions are satisfied. |

| REQ-010 | The system shall preserve component identity and evidence provenance throughout classification. |
| REQ-011 | Each finding shall retain an explicit target-component association. |
| REQ-012 | Findings from supplementary components shall remain independently attributable whether components are inspected individually or together. |
| REQ-013 | The system shall reject or escalate unresolved component associations rather than silently transferring findings between targets. |

V1 implements a simulated, contract-driven pipeline for these requirements. Passing tests demonstrates the tested software contracts and behaviour;
it does not establish field accuracy or operational suitability.

## 8. Assumptions and Constraints

- Initial inputs and model outputs are deterministic fixtures or manually supplied mock proposals, not live images or live model responses.
- Ground-truth labels are explicitly authored for synthetic test cases; they are not field-validated data.
- A test case distinguishes the annotated condition from the system's observed detections and associations.
- Confidence values supplied by a model or detector are not automatically calibrated probabilities.
- The prototype's thresholds and policies are engineering hypotheses, not certified safety controls.
- The mock adapter returns fixed responses independently of prompt content. Therefore, the B1/C1 experiment validates controlled execution, paired evaluation,
  and report reproducibility; it cannot establish that C1 improves actual model behaviour.
- Any future use of real images, external models, or operational criteria requires permission and an appropriate data-handling review.

## 9. V1 Deliverables

1. Project scope and evaluation-plan documents.
2. Architecture and design-decision documentation.
3. Versioned baseline B1 and candidate C1 prompt templates.
4. Small labeled synthetic evaluation dataset with documented cases.
5. C++ environment/domain contracts, integrity validation, decision policy, and evaluation engine.
6. Python orchestration, model-adapter boundary, mock adapter, and Python/C++ integration.
7. Reproducible evaluation runner and metric calculations.
8. Controlled prompt-comparison workflow and JSON/Markdown experiment reports.
9. Custom inspection runner using user-supplied inspection JSON and a manually supplied mock proposal.
10. Terminal CLI, build script, automated tests, user guide, README, and limitations documentation.

## 10. V1 Completion Criteria

The V1 functional implementation is considered complete when:

- The target decision and allowed classifications are explicit.
- Evidence, coverage, target association, and ground-truth separation are documented and enforced by the implemented contracts where applicable.
- Component-level classifications and inspection-level statuses remain distinct.
- Primary, supplementary, and critical target handling is defined.
- Provisional thresholds and their limitations are documented.
- The C++ core is integrated with Python without duplicating authoritative decision or evaluation logic in Python.
- Baseline and candidate prompt versions can be executed in a controlled paired comparison.
- Evaluation metrics retain their numerators and denominators, with zero-denominator results represented as not applicable.
- Experiment reports preserve the dataset and prompt identity through hashes and record per-case comparisons.
- Custom inspection execution works without evaluator ground truth.
- C++ and Python test suites pass, and the CLI workflows are manually exercised.
- No project statement implies official inspection-policy or safety certification.

The functional implementation and its tests have been completed. Final documentation review, repository hygiene, licensing, README/help material,
and release preparation remain before publication.
