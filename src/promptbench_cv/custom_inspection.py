import json
from dataclasses import dataclass

from .evaluation_case_loader import (
    EvaluationCaseError,
    parse_inspection_data,
)
from .models import Inspection, Evidence
from .pipeline import run_agent, AgentRunResult
from .model_adapter import ModelAdapter
from .cpp_core_adapter import CppCoreAdapter


class CustomInspectionError(ValueError):
    """Raised when custom inspection input is invalid."""


@dataclass
class CustomInspectionInput:
    """Inspection data supplied independently of evaluation fixtures."""

    inspection: Inspection
    target_evidence: dict[str, list[Evidence]]


def parse_custom_inspection_json(
    raw_json: str,
) -> CustomInspectionInput:
    """Parse inspection JSON and its target-evidence assignments."""

    try:
        data = json.loads(raw_json)
    except (json.JSONDecodeError, TypeError) as exc:
        raise CustomInspectionError(
            "Custom inspection input is not valid JSON."
        ) from exc

    if not isinstance(data, dict):
        raise CustomInspectionError(
            "Custom inspection JSON must be an object."
        )

    expected_fields = {"inspection", "target_evidence"}

    if set(data.keys()) != expected_fields:
        raise CustomInspectionError(
            "Custom inspection JSON must contain exactly "
            "'inspection' and 'target_evidence'."
        )

    try:
        inspection = parse_inspection_data(data["inspection"])
    except EvaluationCaseError as exc:
        raise CustomInspectionError(str(exc)) from exc

    assignments = data["target_evidence"]

    if not isinstance(assignments, list):
        raise CustomInspectionError(
            "target_evidence must be a list."
        )

    evidence_by_id = {
        evidence.evidence_id: evidence
        for evidence in inspection.evidence
    }

    target_ids = {
        target.component_id
        for target in inspection.targets
    }

    target_evidence = {}

    for index, item in enumerate(assignments):
        field = f"target_evidence[{index}]"

        if not isinstance(item, dict):
            raise CustomInspectionError(
                f"{field} must be an object."
            )

        if set(item.keys()) != {"component_id", "evidence_ids"}:
            raise CustomInspectionError(
                f"{field} must contain exactly component_id "
                "and evidence_ids."
            )

        component_id = item["component_id"]

        if not isinstance(component_id, str) or not component_id.strip():
            raise CustomInspectionError(
                f"{field}.component_id must be a non-empty string."
            )

        if component_id in target_evidence:
            raise CustomInspectionError(
                f"Duplicate target-evidence assignment: {component_id}."
            )

        if component_id not in target_ids:
            raise CustomInspectionError(
                f"Unknown target component: {component_id}."
            )

        evidence_ids = item["evidence_ids"]

        if not isinstance(evidence_ids, list):
            raise CustomInspectionError(
                f"{field}.evidence_ids must be a list."
            )

        if not all(
            isinstance(evidence_id, str) and evidence_id.strip()
            for evidence_id in evidence_ids
        ):
            raise CustomInspectionError(
                f"{field}.evidence_ids must contain non-empty strings."
            )

        if len(evidence_ids) != len(set(evidence_ids)):
            raise CustomInspectionError(
                f"{field}.evidence_ids contains duplicates."
            )

        unknown_ids = set(evidence_ids) - set(evidence_by_id)

        if unknown_ids:
            raise CustomInspectionError(
                f"{component_id} references unknown evidence IDs: "
                f"{sorted(unknown_ids)}."
            )

        target_evidence[component_id] = [
            evidence_by_id[evidence_id]
            for evidence_id in evidence_ids
        ]

    if set(target_evidence) != target_ids:
        missing = target_ids - set(target_evidence)

        raise CustomInspectionError(
            "Every inspection target must have exactly one "
            f"target-evidence assignment. Missing: {sorted(missing)}."
        )

    return CustomInspectionInput(
        inspection=inspection,
        target_evidence=target_evidence,
    )


def run_custom_inspection(
    custom_input: CustomInspectionInput,
    component_id: str,
    adapter: ModelAdapter,
    core_adapter: CppCoreAdapter,
) -> AgentRunResult:
    """Run one selected target through the existing agent pipeline."""

    if not isinstance(custom_input, CustomInspectionInput):
        raise CustomInspectionError(
            "Expected a CustomInspectionInput instance."
        )

    if component_id not in custom_input.target_evidence:
        raise CustomInspectionError(
            f"Unknown target component: {component_id}."
        )

    return run_agent(
        inspection=custom_input.inspection,
        component_id=component_id,
        target_evidence=custom_input.target_evidence[component_id],
        adapter=adapter,
        core_adapter=core_adapter,
    )

