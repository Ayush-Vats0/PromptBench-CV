# PromptBench-CV — Architecture

**Version:** 1.0 
**Project:** PromptBench-CV 
**Task:** Task 001 — Visible Corrosion Evidence Classification 
**Status:** Approved V1 architecture

## 1. Purpose

PromptBench-CV is a compact agentic inspection-classification and prompt-evaluation application.

Its purpose is to evaluate visible corrosion evidence for identified tower components while demonstrating:

- Agent architecture and responsibility separation.
- Explicit input/output contracts.
- Controlled model interaction.
- Structured response validation.
- Deterministic decision-making.
- Prompt evaluation and regression testing.

The project is a simulated engineering prototype. It is not an official inspection or safety-certification system.

## 2. System Architecture

The application follows a modular, single-agent architecture.

### Processing flow

CLI / Evaluation Runner 
→ Agent Pipeline 
→ Prompt Builder and Model Adapter 
→ Output Validation 
→ Decision Policy 
→ Evaluation and Reporting

### Components

**2.1 CLI / Evaluation Runner**

- Loads evaluation cases.
- Initiates pipeline execution.
- Supplies evaluator-only ground truth to the evaluation layer.
- Produces evaluation results and reports.

**2.2 Agent Pipeline**

Coordinates the inspection-classification workflow.

- Receives prepared inspection information.
- Selects the target to assess.
- Invokes prompt construction.
- Calls the model adapter.
- Converts the response into an AgentProposal.
- Passes the proposal to deterministic validation.

**2.3 Prompt Builder**

- Constructs model instructions.
- Supplies relevant target and evidence information.
- Maintains baseline and candidate prompt variants.
- Excludes ground truth and expected evaluation outcomes.

**2.4 Model Adapter**

Provides a replaceable interface for model invocation.

V1 uses a deterministic mock implementation. A future real LLM/VLM adapter must implement the same interface.

The adapter does not establish whether a response is factually correct.

**2.5 Output Validation**

Checks:

- Response structure and required fields.
- Classification values.
- Target identity.
- Evidence references.
- Evidence-to-target association.
- Classification-specific requirements.

Invalid proposals are rejected and their validation failures retained.

**2.6 Decision Policy**

- Determines whether a proposal can be accepted.
- Enforces component-level classification requirements.
- Produces accepted ComponentClassification records.
- Applies inspection-level aggregation rules.
- Produces an InspectionDecision.

A rejected proposal is not automatically converted into UNKNOWN. The policy must determine the appropriate outcome from the available authoritative inspection context.

**2.7 Evaluation and Reporting**

- Executes deterministic evaluation cases.
- Compares accepted results against isolated ground truth.
- Calculates agreed metrics.
- Categorizes failures.
- Compares baseline and candidate prompt configurations.

## 3. Domain Model

The following records form the V1 domain model.

### Inspection

- inspection_id
- targets
- evidence
- detections

### TargetComponent

- component_id
- role
- is_critical
- visibility
- coverage_status
- detector_capability

### Evidence

- evidence_id
- source_reference
- provenance

### Detection

- detection_id
- defect_type
- evidence_id
- associated_component_id
- association_status

### AgentProposal

- inspection_id
- component_id
- classification
- evidence_references
- reasoning_summary
- unknown_reason

### ComponentClassification

- inspection_id
- component_id
- classification
- unknown_reason
- supporting_evidence_ids

### InspectionDecision

- inspection_id
- status
- unresolved_association_count
- review_reasons

Evaluation records are maintained separately from agent input. Ground truth must never be exposed to the agent or model adapter.

## 4. Enumerations

- Classification: PRESENT, ABSENT, UNKNOWN
- TargetRole: PRIMARY, SUPPLEMENTARY
- AssociationStatus: RESOLVED, UNRESOLVED
- VisibilityStatus: ADEQUATE, INADEQUATE, UNKNOWN
- InspectionStatus: ACCEPTED, ACCEPTED_WITH_EXCEPTIONS, REVIEW_REQUIRED
- UnknownReason: INSUFFICIENT_VISIBILITY, INSUFFICIENT_COVERAGE, CAPABILITY_UNVERIFIED, ASSOCIATION_UNRESOLVED, INSUFFICIENT_EVIDENCE, OTHER

Coverage status and detector capability use tri-state values: true, false, or null (not established).

## 5. Responsibility Boundaries

The agent proposes classifications.

The model generates responses.

The validation layer checks contracts and semantic constraints.

The decision policy determines accepted component classifications and inspection-level outcomes.

The evaluator independently measures system performance against ground truth.

No model response is automatically authoritative.

## 6. Core Invariants

1. Component identifiers must be unique within an inspection.
2. Every detection must reference existing evidence.
3. A resolved association must reference a component in the inspection scope.
4. An unresolved association must not silently identify a component.
5. Every classification must identify its target component.
6. UNKNOWN requires an UNKNOWN reason.
7. PRESENT and ABSENT must not carry an UNKNOWN reason.
8. ABSENT requires adequate visibility, established coverage and suitable detector capability.
9. Evidence references must belong to the relevant inspection.
10. Ground truth must remain isolated from agent input.

## 7. Implementation Structure

```text
src/
└── promptbench_cv/
    ├── __init__.py
    ├── models.py
    ├── contracts.py
    ├── prompt_builder.py
    ├── model_adapter.py
    ├── pipeline.py
    ├── decision_policy.py
    └── evaluation.py
```

The command-line entry point initially resides in:

```text
scripts/run_evaluation.py
```

Tests reside in the existing tests directory.

## 8. V1 Scope Boundary

The implementation uses:

- One task-specific agent.
- One classification task.
- Deterministic mock model responses.
- Synthetic evaluation fixtures.
- A replaceable model adapter.
- A command-line workflow.

Multi-agent orchestration, databases, RAG, dashboards, distributed infrastructure, model training and production deployment are excluded.

## 9. Completion Objective

The completed V1 must execute the classification pipeline, enforce its contracts and policies, evaluate results reproducibly, 
compare prompt variants and provide sufficient documentation for independent execution and review.
