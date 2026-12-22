from enum import Enum


class PromptVersion(Enum):
    """Supported prompt-template versions."""

    B1 = "B1"
    C1 = "C1"


BASELINE_INSTRUCTIONS = """
CLASSIFICATION RULES

1. PRESENT:
   Use when sufficient target-specific evidence supports visible corrosion.

2. ABSENT:
   Use only when visibility is adequate, coverage is sufficient,
   detector capability is verified, and no corrosion is observed.

3. UNKNOWN:
   Use when the available evidence or assessment is insufficient
   to support PRESENT or ABSENT.

IMPORTANT CONSTRAINTS

- Classify only the specified target component.
- Do not transfer evidence from another component.
- Do not treat an unresolved association as target-specific evidence.
- Absence of a detection does not, by itself, establish absence of corrosion.
- Do not infer adequate visibility, coverage, or detector capability.
- Do not invent evidence or claim observations that are not supported.
- If uncertain, choose UNKNOWN and provide the appropriate reason.
- Return a proposal, not an authoritative inspection decision.

RESPONSE FORMAT

Return:
- classification: PRESENT, ABSENT, or UNKNOWN
- evidence_references: list of evidence IDs supporting the proposal
- reasoning_summary: concise explanation
- unknown_reason: reason when classification is UNKNOWN;
  otherwise null
""".strip()


CANDIDATE_INSTRUCTIONS = """
CLASSIFICATION RULES

1. PRESENT:
   Use only when sufficient target-specific evidence supports visible
   corrosion.

2. ABSENT:
   Use only when visibility is adequate, coverage is sufficient,
   detector capability is verified, and no corrosion is observed.

3. UNKNOWN:
   Use when the available evidence or assessment is insufficient
   to support PRESENT or ABSENT.

IMPORTANT CONSTRAINTS

- Classify only the specified target component.
- Use only evidence supplied in the TARGET-SCOPED EVIDENCE section.
- Every evidence reference must exactly match a supplied Evidence ID.
- Do not invent, modify, or infer evidence references.
- Do not transfer evidence from another component.
- Do not treat an unresolved association as target-specific evidence.
- Absence of a detection does not, by itself, establish absence of corrosion.
- Do not infer adequate visibility, coverage, or detector capability.
- If uncertain, choose UNKNOWN and provide the appropriate reason.
- Return a proposal, not an authoritative inspection decision.

OUTPUT CONTRACT

Return exactly one valid JSON object.
Do not include Markdown fences, commentary, or text outside the JSON.
Do not include additional fields.

The JSON object must contain exactly these four fields:

{
  "classification": "PRESENT | ABSENT | UNKNOWN",
  "evidence_references": [],
  "reasoning_summary": "Concise explanation",
  "unknown_reason": null
}

FIELD REQUIREMENTS

1. classification:
   Must be exactly one of PRESENT, ABSENT, or UNKNOWN.

2. evidence_references:
   Must be a JSON array of strings.
   Each string must exactly match an Evidence ID supplied for this target.
   Use an empty array when no supplied evidence supports the proposal.

3. reasoning_summary:
   Must be a JSON string containing a concise explanation.
   Do not include unsupported observations or conclusions.

4. unknown_reason:
   When classification is UNKNOWN, use exactly one of:
   INSUFFICIENT_VISIBILITY
   INSUFFICIENT_COVERAGE
   CAPABILITY_UNVERIFIED
   ASSOCIATION_UNRESOLVED
   INSUFFICIENT_EVIDENCE
   OTHER

   When classification is PRESENT or ABSENT, use JSON null.
""".strip()


def get_prompt_instructions(version: PromptVersion) -> str:
    """Return the instruction text for a supported prompt version."""

    if not isinstance(version, PromptVersion):
        raise ValueError("version must be a PromptVersion.")

    if version == PromptVersion.B1:
        return BASELINE_INSTRUCTIONS

    if version == PromptVersion.C1:
        return CANDIDATE_INSTRUCTIONS

    raise ValueError(f"Unsupported prompt version: {version}")

