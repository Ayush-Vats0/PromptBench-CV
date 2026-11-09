
# PromptBench-CV — Project Scope

**Project:** Prompt Evaluation & Reliability Engineering Harness for CV/LLM Pipelines
**Version:** 0.1

## 1. Purpose

PromptBench-CV is a reproducible evaluation and reliability-testing harness for structured outputs from computer-vision (CV), 
optical-character-recognition (OCR), vision-language-model (VLM), and large-language-model (LLM) workflows.

The initial use case is a simulated tower-inspection workflow. Given evidence about one or more identified tower components, 
the system classifies whether visible corrosion is supported for each specified target. The project focuses on prompt behavior, evidence handling, 
target association, output validation, evaluation, and failure analysis. It is not an official inspection system or an implementation of any tower operator's 
inspection standard.

The central engineering principle is that a prompt is one component of a measurable, versioned, validated software system. 
A plausible model response is not, by itself, proof that the underlying physical condition is true.

## 2. Initial use case and decision

**Task 001 — Visible Corrosion Evidence Classification**

For each specified target component, determine whether the supplied evidence supports a visible corrosion finding.

Allowed component-level classifications:

- `PRESENT`: visible corrosion is supported by sufficient, target-specific evidence.
- `ABSENT`: the target has sufficient visibility and inspection coverage, the detection process is suitable and sufficiently reliable for the relevant corrosion 
   appearance, and no corrosion is observed on that target.
- `UNKNOWN`: available evidence is insufficient, target visibility or coverage is inadequate, target association is unresolved, or another defined condition 
   prevents a defensible classification.

`ABSENT` means that the defined inspection process found no corrosion under adequate evidence and coverage conditions. 
It must not be used as a synonym for “no detection was returned” when coverage or detector reliability is not established.

The classifier must not infer hidden corrosion, structural integrity, load capacity, safety, repair urgency, or maintenance action from the supplied evidence.

## 3. Scope

### 3.1 In scope

1. Define inspection tasks, inputs, labels, decision policies, and output contracts.
2. Maintain versioned prompt templates and controlled prompt variants.
3. Use deterministic fixtures and mock model responses initially, so experiments are reproducible without paid model calls.
4. Validate structured outputs against a schema and additional semantic/business invariants.
5. Preserve target identity, finding-to-component association, evidence references, and provenance.
6. Evaluate baseline and candidate prompt/system configurations against labeled test cases.
7. Calculate and report classification, format-compliance, uncertainty, and reliability metrics.
8. Detect and categorize failures such as missed findings, false positives, scope violations, incorrect associations, insufficient evidence, and malformed output.
9. Add bounded retries, fallback behavior, and human-review escalation in later project stages.
10. Introduce CV/OCR/VLM evidence integration incrementally, using synthetic or otherwise permitted data.

### 3.2 Out of scope

- Training or fine-tuning a computer-vision or language model.
- Building a complete production tower-inspection platform.
- Establishing or representing official tower-inspection, engineering, or safety standards.
- Making structural-safety, fitness-for-service, repair, or maintenance decisions.
- Using proprietary employer/client prompts, inspection images, records, or other NDA-protected information.
- Depending on a live model API for the initial deterministic test suite.
- Adding LangChain, Pinecone, or other frameworks merely for appearance; each dependency must serve a defined requirement.

## 4. Users and system boundary

The project is an engineering prototype for developers and evaluators of CV/LLM pipelines. It accepts prepared inspection evidence and 
produces component-level classifications plus an inspection-level processing status. It does not own image capture, physical inspection, 
ground-truth adjudication, or operational authorization.

A future reference pipeline may contain:

1. Input acquisition — image references, inspection identifiers, target list, and metadata.
2. CV/OCR processing — image quality, component localization, defect detections, segmentation, or text extraction.
3. Evidence preparation — normalized observations, confidence/quality metadata, coordinates/crops, and provenance.
4. Prompt/orchestration — task instructions, approved criteria, evidence, and model invocation.
5. Validation and decision policy — schema checks, target association checks, coverage checks, and aggregate inspection policy.
6. Output — component classifications, evidence references, exceptions, and inspection-level status.

Each stage should have an explicit input/output contract. An upstream detection or association error must not automatically be attributed to the prompt or LLM.

## 5. Target identity, scope, and association policy

### 5.1 Target isolation

Every inspection request must identify its target component or set of target components. A finding may support a target's classification only 
when the finding is reliably associated with that target.

### 5.2 Supplementary targets

Primary and supplementary targets may be inspected in one image or in separate images. Joint processing is permitted, 
but each finding must retain an explicit component identity and evidence reference. Findings from supplementary or nearby components 
must not be transferred to a primary target merely because the components appear in the same image or request.

### 5.3 Association uncertainty

If the system cannot reliably determine which target a finding belongs to, the affected component receives `UNKNOWN` and the association is recorded as unresolved. 
The system must not silently reassign the finding or convert the uncertainty into `ABSENT` or `PRESENT`.

An unresolved association should not automatically invalidate all other independently verified components. 
The inspection-level policy determines whether the request can be accepted with exceptions or requires review.

### 5.4 Detection versus physical truth

“No defect detected” and “defect absence established” are different statements. An `ABSENT` classification requires adequate target visibility, 
adequate inspection coverage, and a detection process suitable for the relevant defect appearance. 
Image visibility alone does not prove detector coverage or correct component association.

## 6. Initial aggregate association policy

The following thresholds are provisional, configurable assumptions for this simulated project. They are not industry standards and 
must be validated against representative test cases before any operational use.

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

### 6.1 Inspection-level statuses

- `ACCEPTED`: no unresolved associations and all applicable checks pass.
- `ACCEPTED_WITH_EXCEPTIONS`: one or more unresolved associations exist, but all overall, primary, and critical-primary limits pass. 
   Affected component classifications remain `UNKNOWN`.
- `REVIEW_REQUIRED`: any applicable unresolved-association limit is exceeded, or another policy-defined review condition is triggered.

These aggregate statuses do not overwrite component-level classifications. A request may contain valid results for some components and `UNKNOWN` for others 
while receiving `REVIEW_REQUIRED` at the inspection level.

### 6.2 Scope of the threshold

The formulas above govern unresolved **component associations**. They do not automatically count every `UNKNOWN` classification. 
Image-quality failures, missing evidence, and other unknown reasons should be tracked separately and may receive their own acceptance rules in a later version.

## 7. Initial requirements

| ID | Requirement |
|---|---|
| REQ-001 | The system shall classify corrosion evidence for one specified target component. |
| REQ-002 | The system shall return one of `PRESENT`, `ABSENT`, or `UNKNOWN` for each target. |
| REQ-003 | The system shall not use findings from nearby or out-of-scope components as evidence for the target. |
| REQ-004 | The system shall return `UNKNOWN` when target visibility or evidence is insufficient. |
| REQ-005 | The system shall return `ABSENT` only when target visibility, inspection coverage, and relevant detection capability are sufficient 
and no corrosion is observed on the target. |
| REQ-006 | Every `PRESENT` classification shall include supporting target-specific evidence. |
| REQ-007 | Every `UNKNOWN` classification shall include a reason code or explanation. |
| REQ-008 | The system shall distinguish no defect detected from sufficient evidence to establish defect absence. |
| REQ-009 | The system shall not classify a target as `ABSENT` solely because no target-specific detection was supplied unless required coverage 
and reliability conditions are satisfied. |
| REQ-010 | The system shall preserve component identity and evidence provenance throughout classification. |
| REQ-011 | Each finding shall retain an explicit target-component association. |
| REQ-012 | Findings from supplementary components shall remain independently attributable whether components are inspected individually or together. |
| REQ-013 | The system shall reject or escalate unresolved component associations rather than silently transferring findings between targets. |

## 8. Assumptions and constraints

- Initial inputs and model outputs may be deterministic fixtures rather than live images or model responses.
- Ground-truth labels will be explicitly authored for synthetic test cases; they must not be presented as field-validated data.
- A test case must distinguish the physical/annotated condition from the system's observed detections and associations.
- Confidence values supplied by a model or detector are not automatically calibrated probabilities.
- The prototype's thresholds and policies are engineering hypotheses, not certified safety controls.
- Any future use of real images, external models, or operational criteria requires permission and an appropriate data-handling review.

## 9. Initial deliverables

1. Project scope and evaluation-plan documents.
2. Versioned baseline prompt and candidate prompt(s).
3. Small labeled synthetic evaluation dataset with documented cases.
4. JSON output schema and semantic validators.
5. Reproducible evaluation runner and metric calculations.
6. Baseline-versus-candidate report and categorized failure analysis.
7. Architecture and design-decision documentation.
8. Demonstration, README, limitations, and interview-defense material.

## 10. Definition of done for the initial specification

The initial specification is ready for implementation when:

- The target decision and allowed labels are explicit.
- Evidence, coverage, and association assumptions are documented.
- Component-level and inspection-level statuses are distinct.
- Primary, supplementary, and critical target handling is defined.
- Provisional thresholds and their limitations are documented.
- Evaluation scenarios can be derived from each requirement.
- No project statement implies official inspection-policy or safety certification.
