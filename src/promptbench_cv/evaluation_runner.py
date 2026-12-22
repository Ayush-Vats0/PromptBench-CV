from dataclasses import dataclass
from enum import Enum
from .prompt_templates import PromptVersion
from .contracts import ContractError
from .cpp_core_adapter import CppCoreAdapter
from .evaluation_models import (
    EvaluationCase,
    ExpectedExecutionStage,
)
from .model_adapter import MockModelAdapter
from .models import Evidence
from .pipeline import PipelineError, run_agent

class ObservedExecutionStage(Enum):
    """Execution stage actually reached by a target."""

    MODEL_INVOKED = "MODEL_INVOKED"
    REJECTED_BEFORE_MODEL = "REJECTED_BEFORE_MODEL"
    FAILED = "FAILED"


class ExecutionStatus(Enum):
    """Whether target execution completed successfully."""

    SUCCEEDED = "SUCCEEDED"
    REJECTED = "REJECTED"
    FAILED = "FAILED"


@dataclass
class TargetExecutionResult:
    """Observed execution outcome for one inspection target."""

    component_id: str
    observed_stage: ObservedExecutionStage
    execution_status: ExecutionStatus
    model_invocation_count: int
    core_result: dict | None = None
    error_type: str | None = None
    error_message: str | None = None


@dataclass
class CaseExecutionResult:
    """Observed execution results for one evaluation case."""

    case_id: str
    target_results: list[TargetExecutionResult]
    execution_mismatches: list[str]

@dataclass
class PromptComparisonExecutionResult:
    """Execution results for both prompt versions."""

    baseline_results: list[CaseExecutionResult]
    candidate_results: list[CaseExecutionResult]

@dataclass
class PromptComparisonEvaluationResult:
    """Paired evaluation results for B1 and C1."""

    baseline_aggregate: dict
    candidate_aggregate: dict
    baseline_case_results: dict
    candidate_case_results: dict
    metric_comparisons: dict
    case_comparisons: list[dict]

class _MissingMockResponseAdapter:
    """Fails if execution reaches a target without a mock response."""

    def __init__(self, component_id: str):
        self.component_id = component_id
        self.call_count = 0

    def generate(self, prompt: str) -> str:
        self.call_count += 1

        raise PipelineError(
            f"No mock response was supplied for target "
            f"{self.component_id}, but model invocation was attempted."
        )


def _get_target_evidence(
    case: EvaluationCase,
    component_id: str,
) -> list[Evidence]:
    """Resolve the evidence assigned to one target."""

    target_input = next(
        (
            item
            for item in case.agent_input.target_evidence
            if item.component_id == component_id
        ),
        None,
    )

    if target_input is None:
        raise ValueError(
            f"No target evidence record found for {component_id}."
        )

    evidence_by_id = {
        item.evidence_id: item
        for item in case.agent_input.inspection.evidence
    }

    resolved_evidence = []

    for evidence_id in target_input.evidence_ids:
        evidence = evidence_by_id.get(evidence_id)

        if evidence is None:
            raise ValueError(
                f"Evidence {evidence_id} assigned to {component_id} "
                f"does not exist in the inspection."
            )

        resolved_evidence.append(evidence)

    return resolved_evidence


def _get_mock_response(
    case: EvaluationCase,
    component_id: str,
) -> str | None:
    """Retrieve the response assigned to a target, if available."""

    response = next(
        (
            item
            for item in case.mock_responses
            if item.component_id == component_id
        ),
        None,
    )

    return None if response is None else response.raw_response


def execute_target(
    case: EvaluationCase,
    component_id: str,
    core_adapter: CppCoreAdapter,
    prompt_version: PromptVersion = PromptVersion.B1,
) -> TargetExecutionResult:
    """Execute one target and record its actual execution outcome."""

    target_evidence = _get_target_evidence(
        case=case,
        component_id=component_id,
    )

    raw_response = _get_mock_response(
        case=case,
        component_id=component_id,
    )

    if raw_response is None:
        model_adapter = _MissingMockResponseAdapter(component_id)
    else:
        model_adapter = MockModelAdapter(raw_response)

    try:
        agent_result = run_agent(
            inspection=case.agent_input.inspection,
            component_id=component_id,
            target_evidence=target_evidence,
            adapter=model_adapter,
            core_adapter=core_adapter,
            prompt_version=prompt_version,
        )

        if model_adapter.call_count != 1:
            return TargetExecutionResult(
                component_id=component_id,
                observed_stage=(
                    ObservedExecutionStage.MODEL_INVOKED
                    if model_adapter.call_count > 0
                    else ObservedExecutionStage.FAILED
                ),
                execution_status=ExecutionStatus.FAILED,
                model_invocation_count=model_adapter.call_count,
                error_type="ExecutionContractError",
                error_message=(
                    "Expected exactly one model invocation, "
                    f"observed {model_adapter.call_count}."
                ),
            )

        component_result = agent_result.core_result.get(
            "component_classification"
        )

        if component_result is None:
            return TargetExecutionResult(
                component_id=component_id,
                observed_stage=ObservedExecutionStage.MODEL_INVOKED,
                execution_status=ExecutionStatus.FAILED,
                model_invocation_count=model_adapter.call_count,
                core_result=agent_result.core_result,
                error_type="MissingComponentClassification",
                error_message=(
                    "C++ processing completed without returning "
                    "a component classification."
                ),
            )

        return TargetExecutionResult(
            component_id=component_id,
            observed_stage=ObservedExecutionStage.MODEL_INVOKED,
            execution_status=ExecutionStatus.SUCCEEDED,
            model_invocation_count=model_adapter.call_count,
            core_result=agent_result.core_result,
        )

    except ContractError as exc:
        if model_adapter.call_count == 0:
            observed_stage = (
                ObservedExecutionStage.REJECTED_BEFORE_MODEL
            )
            execution_status = ExecutionStatus.REJECTED
        else:
            observed_stage = ObservedExecutionStage.MODEL_INVOKED
            execution_status = ExecutionStatus.FAILED

        return TargetExecutionResult(
            component_id=component_id,
            observed_stage=observed_stage,
            execution_status=execution_status,
            model_invocation_count=model_adapter.call_count,
            error_type=type(exc).__name__,
            error_message=str(exc),
        )

    except PipelineError as exc:
        observed_stage = (
            ObservedExecutionStage.MODEL_INVOKED
            if model_adapter.call_count > 0
            else ObservedExecutionStage.FAILED
        )

        return TargetExecutionResult(
            component_id=component_id,
            observed_stage=observed_stage,
            execution_status=ExecutionStatus.FAILED,
            model_invocation_count=model_adapter.call_count,
            error_type=type(exc).__name__,
            error_message=str(exc),
        )


def execute_case(
    case: EvaluationCase,
    core_adapter: CppCoreAdapter,
    prompt_version: PromptVersion = PromptVersion.B1,
) -> CaseExecutionResult:
    """Execute every target in one evaluation case."""

    target_results = []
    execution_mismatches = []

    expected_outcomes = {
        item.component_id: item
        for item in case.evaluator_data.expected_execution_outcomes
    }

    actual_component_ids = set()

    for target in case.agent_input.inspection.targets:
        component_id = target.component_id
        actual_component_ids.add(component_id)

        result = execute_target(
            case=case,
            component_id=component_id,
            core_adapter=core_adapter,
            prompt_version=prompt_version,
        )

        target_results.append(result)

        expected = expected_outcomes.get(component_id)

        if expected is None:
            execution_mismatches.append(
                f"{component_id}: no expected execution outcome found."
            )
            continue

        expected_stage = expected.expected_stage.value
        observed_stage = result.observed_stage.value

        if observed_stage != expected_stage:
            execution_mismatches.append(
                f"{component_id}: expected {expected_stage}, "
                f"observed {observed_stage}."
            )

    for expected_component_id in expected_outcomes:
        if expected_component_id not in actual_component_ids:
            execution_mismatches.append(
                f"{expected_component_id}: expected execution outcome "
                f"references a target not present in the inspection."
            )

    return CaseExecutionResult(
        case_id=case.case_id,
        target_results=target_results,
        execution_mismatches=execution_mismatches,
    )


def build_case_evaluation_payload(
    case: EvaluationCase,
    execution_result: CaseExecutionResult,
    core_adapter: CppCoreAdapter,
) -> dict:
    """Assemble one case's actual and evaluator-only evaluation inputs."""

    if execution_result.execution_mismatches:
        raise RuntimeError(
            f"{case.case_id} has execution mismatches: "
            f"{execution_result.execution_mismatches}"
        )

    target_results_by_id = {
        result.component_id: result
        for result in execution_result.target_results
    }

    component_results = []
    observations = []

    for target in case.agent_input.inspection.targets:
        component_id = target.component_id
        execution = target_results_by_id.get(component_id)

        if execution is None:
            raise RuntimeError(
                f"No execution result found for target {component_id}."
            )

        if execution.observed_stage == ObservedExecutionStage.MODEL_INVOKED:
            if execution.execution_status != ExecutionStatus.SUCCEEDED:
                raise RuntimeError(
                    f"Target {component_id} did not complete successfully: "
                    f"{execution.error_message}"
                )

            if execution.core_result is None:
                raise RuntimeError(
                    f"Target {component_id} has no C++ core result."
                )

            classification = execution.core_result.get(
                "component_classification"
            )
            validation = execution.core_result.get("validation")

            if classification is None or validation is None:
                raise RuntimeError(
                    f"Target {component_id} is missing classification "
                    "or validation output."
                )

            component_results.append(classification)

            observations.append(
                {
                    "schema_valid": True,
                    "semantic_valid": validation["status"] == "VALID",
                    "scope_check_applicable": False,
                    "scope_violation": False,
                    "association_results": [],
                }
            )

        elif (
            execution.observed_stage
            == ObservedExecutionStage.REJECTED_BEFORE_MODEL
        ):
            unresolved_evidence_ids = sorted(
                {
                    detection.evidence_id
                    for detection in case.agent_input.inspection.detections
                    if detection.association_status.value == "UNRESOLVED"
                    and component_id in detection.candidate_component_ids
                }
            )

            if not unresolved_evidence_ids:
                raise RuntimeError(
                    f"Target {component_id} was rejected before model "
                    "invocation, but no unresolved evidence identifies "
                    "it as a candidate."
                )

            component_results.append(
                {
                    "inspection_id":
                        case.agent_input.inspection.inspection_id,
                    "component_id": component_id,
                    "classification": "UNKNOWN",
                    "unknown_reason": "ASSOCIATION_UNRESOLVED",
                    "supporting_evidence_ids": unresolved_evidence_ids,
                }
            )

        else:
            raise RuntimeError(
                f"Target {component_id} has unsupported execution stage "
                f"{execution.observed_stage.value}."
            )

    # Attach evaluator-only association adjudications to an existing
    # model-response observation. This does not add an artificial
    # schema/semantic observation to the denominator.
    adjudications = [
        {
            "finding_id": item.finding_id,
            "association_adjudicated": item.association_adjudicated,
            "association_matches_ground_truth":
                item.association_matches_ground_truth,
        }
        for item in case.evaluator_data.association_adjudications
    ]

    if observations and adjudications:
        observations[0]["association_results"] = adjudications

    # Collect all unresolved candidate targets, regardless of defect type.
    unresolved_component_ids = sorted(
        {
            component_id
            for detection in case.agent_input.inspection.detections
            if detection.association_status.value == "UNRESOLVED"
            for component_id in detection.candidate_component_ids
        }
    )

    # Obtain the actual inspection-level decision from the C++ policy.
    actual_inspection_result = core_adapter.evaluate_inspection(
        case.agent_input.inspection
    )

    actual_decision = actual_inspection_result["inspection_decision"]

    expected_status = case.evaluator_data.expected_inspection_status

    status_comparison = None

    if (
        expected_status is not None
        and len(case.agent_input.inspection.targets) > 1
    ):
        status_comparison = {
            "actual": actual_decision["status"],
            "expected": expected_status.value,
        }

    return {
        "case_id": case.case_id,
        "component_results": component_results,
        "ground_truth": [
            {
                "component_id": item.component_id,
                "corrosion_present": item.corrosion_present,
                "definitive_classification_expected":
                    item.definitive_classification_expected,
            }
            for item in case.evaluator_data.ground_truth
        ],
        "target_metadata": [
            {
                "component_id": target.component_id,
                "role": target.role.value,
                "is_critical": target.is_critical,
            }
            for target in case.agent_input.inspection.targets
        ],
        "unresolved_component_ids": unresolved_component_ids,
        "inspection_status_comparison": status_comparison,
        "observations": observations,
    }


def evaluate_case(
    case: EvaluationCase,
    core_adapter: CppCoreAdapter,
) -> dict:
    """Execute and evaluate one complete evaluation case through C++."""

    execution_result = execute_case(
        case=case,
        core_adapter=core_adapter,
    )

    evaluation_payload = build_case_evaluation_payload(
        case=case,
        execution_result=execution_result,
        core_adapter=core_adapter,
    )

    batch_result = core_adapter.evaluate_batch(
        {"cases": [evaluation_payload]}
    )

    case_result = batch_result.get("case_results", {}).get(case.case_id)

    if case_result is None:
        raise RuntimeError(
            f"C++ evaluation façade did not return a result for "
            f"{case.case_id}."
        )

    return {
        "case_id": case.case_id,
        "execution_result": execution_result,
        "evaluation_result": case_result,
    }

def execute_prompt_comparison(
    cases: list[EvaluationCase],
    core_adapter: CppCoreAdapter,
) -> PromptComparisonExecutionResult:
    """Execute the same evaluation cases with B1 and C1."""

    if not cases:
        raise ValueError(
            "At least one evaluation case is required."
        )

    baseline_results = []
    candidate_results = []

    for case in cases:
        baseline_results.append(
            execute_case(
                case=case,
                core_adapter=core_adapter,
                prompt_version=PromptVersion.B1,
            )
        )

        candidate_results.append(
            execute_case(
                case=case,
                core_adapter=core_adapter,
                prompt_version=PromptVersion.C1,
            )
        )

    return PromptComparisonExecutionResult(
        baseline_results=baseline_results,
        candidate_results=candidate_results,
    )

def evaluate_prompt_comparison(
    cases: list[EvaluationCase],
    core_adapter: CppCoreAdapter,
) -> PromptComparisonEvaluationResult:
    """
    Execute and evaluate B1 and C1 using the same evaluation cases.

    Both evaluation arms use the authoritative C++ evaluation engine.
    """

    if not cases:
        raise ValueError(
            "At least one evaluation case is required."
        )

    execution_comparison = execute_prompt_comparison(
        cases=cases,
        core_adapter=core_adapter,
    )

    def evaluate_execution_set(
        execution_results: list[CaseExecutionResult],
    ) -> dict:
        evaluation_payloads = []

        for case, execution_result in zip(cases, execution_results):
            if case.case_id != execution_result.case_id:
                raise RuntimeError(
                    "Execution results do not match evaluation cases."
                )

            payload = build_case_evaluation_payload(
                case=case,
                execution_result=execution_result,
                core_adapter=core_adapter,
            )

            evaluation_payloads.append(payload)

        return core_adapter.evaluate_batch(
            {"cases": evaluation_payloads}
        )

    baseline_batch = evaluate_execution_set(
        execution_comparison.baseline_results
    )

    candidate_batch = evaluate_execution_set(
        execution_comparison.candidate_results
    )

    baseline_aggregate = baseline_batch.get("aggregate_result")
    candidate_aggregate = candidate_batch.get("aggregate_result")

    baseline_case_results = baseline_batch.get("case_results")
    candidate_case_results = candidate_batch.get("case_results")

    if baseline_aggregate is None or candidate_aggregate is None:
        raise RuntimeError(
            "C++ evaluator did not return both aggregate results."
        )

    if baseline_case_results is None or candidate_case_results is None:
        raise RuntimeError(
            "C++ evaluator did not return both sets of case results."
        )

    metric_names = (
        "precision",
        "recall",
        "f1",
        "false_positive_rate",
        "unknown_rate",
        "schema_compliance",
        "semantic_compliance",
        "target_association_accuracy",
        "scope_violation_rate",
        "unresolved_association_rate",
        "inspection_status_accuracy",
    )

    metric_comparisons = {}

    for metric_name in metric_names:
        baseline_metric = baseline_aggregate[metric_name]
        candidate_metric = candidate_aggregate[metric_name]

        baseline_value = baseline_metric["value"]
        candidate_value = candidate_metric["value"]

        if (
            baseline_value is None
            or candidate_value is None
        ):
            value_delta = None
        else:
            value_delta = candidate_value - baseline_value

        metric_comparisons[metric_name] = {
            "baseline": baseline_metric,
            "candidate": candidate_metric,
            "value_delta": value_delta,
            "unchanged": baseline_metric == candidate_metric,
        }

    case_comparisons = []

    for case in cases:
        case_id = case.case_id

        baseline_result = baseline_case_results.get(case_id)
        candidate_result = candidate_case_results.get(case_id)

        if baseline_result is None or candidate_result is None:
            raise RuntimeError(
                f"Missing paired evaluation result for {case_id}."
            )

        case_comparisons.append(
            {
                "case_id": case_id,
                "baseline": baseline_result,
                "candidate": candidate_result,
                "unchanged": baseline_result == candidate_result,
            }
        )

    return PromptComparisonEvaluationResult(
        baseline_aggregate=baseline_aggregate,
        candidate_aggregate=candidate_aggregate,
        baseline_case_results=baseline_case_results,
        candidate_case_results=candidate_case_results,
        metric_comparisons=metric_comparisons,
        case_comparisons=case_comparisons,
    )
