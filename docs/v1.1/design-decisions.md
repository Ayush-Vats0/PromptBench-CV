# PromptBench-CV — Design Decisions

**Project:** PromptBench-CV — Environment-Based Agentic Inspection and Prompt Evaluation Framework
**Version:** 1.1
**Status:** Approved V1 decisions

This document records the architectural and implementation decisions governing PromptBench-CV V1. The original decisions remain in force. Additional decisions document the completed V1 implementation without expanding its frozen functional scope.

## ADR-001 — Single-Agent Architecture

**Decision:** Use one task-specific agent.

**Reason:** The classification task does not require multiple agents. A multi-agent architecture would increase orchestration and implementation complexity without a necessary V1 benefit.

## ADR-002 — Agent and Decision Authority Separation

**Decision:** The agent produces proposals. Deterministic system components validate proposals and determine accepted results.

**Reason:** A model response must not automatically become an authoritative classification.

## ADR-003 — Replaceable Model Adapter

**Decision:** Define a small model adapter interface and implement a deterministic mock first.

**Reason:** The complete pipeline must be testable without paid API calls or external model variability.

## ADR-004 — Separate Proposals and Accepted Classifications

**Decision:** Maintain `AgentProposal` and `ComponentClassification` as separate records.

**Reason:** The system must preserve what the model proposed, even when the proposal is rejected.

## ADR-005 — Three Classification Outcomes

**Decision:** Use `PRESENT`, `ABSENT` and `UNKNOWN`.

**Reason:** Insufficient evidence must not be interpreted as evidence of absence.

## ADR-006 — Target-Specific Evidence Association

**Decision:** Every finding and classification must preserve its component identity and evidence references.

**Reason:** A finding associated with one component must not be transferred to another component.

## ADR-007 — Target Assessment Metadata

**Decision:** Store visibility, coverage status and detector capability on `TargetComponent`.

**Reason:** These properties describe the assessment of a target and may depend on multiple evidence items. They should not be represented as properties of one individual image.

## ADR-008 — Ground Truth Isolation

**Decision:** Keep evaluation ground truth separate from agent input.

**Reason:** Evaluation must measure the system's output without leaking expected results into the model's context.

## ADR-009 — Deterministic Validation and Decision Policy

**Decision:** Enforce structural and semantic requirements outside the model.

**Reason:** Prompts can guide model behaviour but cannot replace deterministic application-level validation.

## ADR-010 — Rejected Proposal Handling

**Decision:** Preserve rejected proposals and their validation failures. Do not automatically convert a rejected proposal into `UNKNOWN`.

**Reason:** Proposal validity and the actual classification outcome are different concerns. The deterministic decision policy must derive an appropriate outcome from the authoritative inspection context.

## ADR-011 — Compact Implementation

**Decision:** Use a small modular Python application with a CLI.

**Reason:** The project exists to demonstrate agentic inspection and prompt-evaluation engineering, not to reproduce the architecture of a large production runtime.

## ADR-012 — Project Scope Freeze

**Decision:** Keep V1 restricted to Task 001 — Visible Corrosion Evidence Classification.

**Reason:** A narrow, completed and reproducible project is the priority. New capabilities require explicit justification against the V1 learning objectives and publication requirements.

## ADR-013 — Python Orchestration and C++ Processing Core

**Decision:** Use Python for agent orchestration, prompt construction, model-adapter interaction, evaluation-case loading, experiment orchestration and the terminal interface. Use C++17 for authoritative inspection/environment contracts, validation, decision policy and evaluation calculations. Connect the two through `pybind11`.

**Reason:** This division keeps orchestration flexible while maintaining a compiled, testable core for deterministic domain processing and evaluation. Python must not independently duplicate the authoritative C++ decision policy or metric calculations.

## ADR-014 — Reuse the Existing Agent Pipeline for Custom Inspections

**Decision:** The custom inspection workflow parses user-supplied inspection data and target-evidence assignments, then reuses the existing `run_agent()` pipeline for the selected target.

**Reason:** A custom input path should exercise the same prompt-building, adapter, response-parsing and C++ processing boundaries as the evaluation workflow. A second independent classification pipeline would risk inconsistent behaviour and duplicate logic.

**V1 boundary:** The custom workflow processes one selected target per execution. It accepts a manually supplied mock proposal; it does not invoke a live model.

## ADR-015 — Keep Custom Inspection Data Separate from Evaluation Data

**Decision:** Custom inspection input contains the inspection object and target-evidence assignments only. It does not require evaluation-case `mock_responses` or `evaluator_data`.

**Reason:** A user-supplied inspection should be processable without supplying ground truth or expected evaluation outcomes. This preserves the separation between agent input and evaluator-only information.

## ADR-016 — Controlled Prompt Comparison and Reproducible Reports

**Decision:** Maintain B1 as the baseline prompt and C1 as the candidate prompt. Execute both against the same evaluation cases and fixture response configuration, evaluate both result sets through the C++ evaluation engine, and record the comparison in JSON and Markdown experiment artifacts.

**Reason:** Paired execution and retained experiment metadata make the comparison process inspectable and reproducible. Dataset and prompt fingerprints help identify the exact inputs and prompt versions used.

**V1 limitation:** The deterministic mock adapter returns fixed responses independently of prompt text. Therefore, this workflow validates comparison and reporting infrastructure; it cannot establish actual prompt-quality improvement or model behaviour.

## ADR-017 — Local Build and Test Entry Point

**Decision:** Provide a root-level `build.sh` script that prepares or reuses the project virtual environment, installs the Python `pybind11` dependency, configures and builds the C++ and Python extension targets, runs CTest, and executes the Python test scripts.

**Reason:** A single documented command makes the V1 build and verification workflow easier to reproduce. System-level Ubuntu prerequisites remain explicit and are installed separately; the script does not use `sudo` or modify system packages.

---

## Decision status

The decisions above define the V1 implementation boundary. They do not authorize live model integration, production service deployment, database integration, multi-agent orchestration, or expansion beyond Task 001.

Any future change to these decisions should be recorded explicitly with its rationale and impact rather than silently changing the V1 baseline.

**PromptBench-CV V1 — Design Decisions**
