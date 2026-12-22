import json
from .prompt_templates import PromptVersion
from dataclasses import dataclass

from .models import (
    Inspection,
    Evidence,
    AgentProposal,
    Classification,
    UnknownReason,
)
from .prompt_builder import build_target_prompt
from .model_adapter import ModelAdapter
from .cpp_core_adapter import CppCoreAdapter


class PipelineError(Exception):
    """Raised when the agent pipeline cannot complete processing."""


@dataclass
class AgentRunResult:
    """Contains the model proposal and the authoritative C++ core result."""

    proposal: AgentProposal
    core_result: dict


def _parse_proposal(
    raw_response: str,
    inspection_id: str,
    component_id: str,
) -> AgentProposal:
    """Convert a raw JSON model response into an AgentProposal."""

    try:
        data = json.loads(raw_response)
    except (json.JSONDecodeError, TypeError) as exc:
        raise PipelineError(
            "Model response is not valid JSON."
        ) from exc

    if not isinstance(data, dict):
        raise PipelineError(
            "Model response must be a JSON object."
        )

    required_fields = {
        "classification",
        "evidence_references",
        "reasoning_summary",
        "unknown_reason",
    }

    if set(data.keys()) != required_fields:
        raise PipelineError(
            "Model response contains missing or unexpected fields."
        )

    try:
        classification = Classification(data["classification"])
    except (ValueError, TypeError):
        raise PipelineError(
            "Model response contains an invalid classification."
        )

    unknown_reason_value = data["unknown_reason"]

    if unknown_reason_value is None:
        unknown_reason = None
    else:
        try:
            unknown_reason = UnknownReason(unknown_reason_value)
        except (ValueError, TypeError):
            raise PipelineError(
                "Model response contains an invalid unknown_reason."
            )

    evidence_references = data["evidence_references"]

    if (
        not isinstance(evidence_references, list)
        or not all(isinstance(item, str) for item in evidence_references)
    ):
        raise PipelineError(
            "evidence_references must be a list of strings."
        )

    reasoning_summary = data["reasoning_summary"]

    if not isinstance(reasoning_summary, str):
        raise PipelineError(
            "reasoning_summary must be a string."
        )

    return AgentProposal(
        inspection_id=inspection_id,
        component_id=component_id,
        classification=classification,
        evidence_references=evidence_references,
        reasoning_summary=reasoning_summary,
        unknown_reason=unknown_reason,
    )


def run_agent(
    inspection: Inspection,
    component_id: str,
    target_evidence: list[Evidence],
    adapter: ModelAdapter,
    core_adapter: CppCoreAdapter,
    prompt_version: PromptVersion = PromptVersion.B1,
) -> AgentRunResult:
    """Run the model and process its proposal through the C++ core."""

    inspection_validation = core_adapter.validate_inspection(
        inspection
    )

    if inspection_validation["status"] != "VALID":
        raise PipelineError(
            "Inspection integrity validation failed: "
            f"{inspection_validation['issues']}"
    )

    prompt = build_target_prompt(
        inspection=inspection,
        component_id=component_id,
        target_evidence=target_evidence,
        prompt_version=prompt_version,
    )

    raw_response = adapter.generate(prompt)

    proposal = _parse_proposal(
        raw_response=raw_response,
        inspection_id=inspection.inspection_id,
        component_id=component_id,
    )

    core_result = core_adapter.evaluate_component(
        inspection=inspection,
        proposal=proposal,
    )

    return AgentRunResult(
        proposal=proposal,
        core_result=core_result,
    )

