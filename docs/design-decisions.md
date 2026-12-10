# PromptBench-CV — Design Decisions

**Version:** 1.0
**Status:** Approved V1 decisions

## ADR-001 — Single-Agent Architecture

**Decision:** Use one task-specific agent.

**Reason:** The classification task does not require multiple agents. A multi-agent architecture would increase orchestration and 
implementation complexity without a necessary V1 benefit.

## ADR-002 — Agent and Decision Authority Separation

**Decision:** The agent produces proposals. Deterministic system components validate proposals and determine accepted results.

**Reason:** A model response must not automatically become an authoritative classification.

## ADR-003 — Replaceable Model Adapter

**Decision:** Define a small model adapter interface and implement a deterministic mock first.

**Reason:** The complete pipeline must be testable without paid API calls or external model variability.

## ADR-004 — Separate Proposals and Accepted Classifications

**Decision:** Maintain AgentProposal and ComponentClassification as separate records.

**Reason:** The system must preserve what the model proposed, even when the proposal is rejected.

## ADR-005 — Three Classification Outcomes

**Decision:** Use PRESENT, ABSENT and UNKNOWN.

**Reason:** Insufficient evidence must not be interpreted as evidence of absence.

## ADR-006 — Target-Specific Evidence Association

**Decision:** Every finding and classification must preserve its component identity and evidence references.

**Reason:** A finding associated with one component must not be transferred to another component.

## ADR-007 — Target Assessment Metadata

**Decision:** Store visibility, coverage status and detector capability on TargetComponent.

**Reason:** These properties describe the assessment of a target and may depend on multiple evidence items. 
They should not be represented as properties of one individual image.

## ADR-008 — Ground Truth Isolation

**Decision:** Keep evaluation ground truth separate from agent input.

**Reason:** Evaluation must measure the system's output without leaking expected results into the model's context.

## ADR-009 — Deterministic Validation and Decision Policy

**Decision:** Enforce structural and semantic requirements outside the model.

**Reason:** Prompts can guide model behaviour but cannot replace deterministic application-level validation.

## ADR-010 — Rejected Proposal Handling

**Decision:** Preserve rejected proposals and their validation failures. Do not automatically convert a rejected proposal into UNKNOWN.

**Reason:** Proposal validity and the actual classification outcome are different concerns. 
The deterministic decision policy must derive an appropriate outcome from the authoritative inspection context.

## ADR-011 — Compact Implementation

**Decision:** Use a small modular Python application with a CLI.

**Reason:** The project exists to demonstrate Chapters 06 and 07, not to reproduce the architecture of a large production runtime.

## ADR-012 — Project Scope Freeze

**Decision:** Keep V1 restricted to Task 001 — Visible Corrosion Evidence Classification.

**Reason:** A narrow, completed and reproducible project is the priority.

New capabilities require explicit justification against the V1 learning objectives and publication requirements.
