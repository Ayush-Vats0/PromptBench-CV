from dataclasses import dataclass
from enum import Enum

from .models import (
    Classification,
    Inspection,
    InspectionStatus,
    UnknownReason,
)


@dataclass
class EvaluationTargetInput:
    """Evidence permitted for one target component."""
    component_id: str
    evidence_ids: list[str]


@dataclass
class EvaluationAgentInput:
    """Information available to the agent during evaluation."""
    inspection: Inspection
    target_evidence: list[EvaluationTargetInput]


@dataclass
class MockModelResponse:
    """Deterministic model response assigned to one target."""
    component_id: str
    raw_response: str


@dataclass
class ComponentGroundTruth:
    """Evaluator-only physical-condition annotation."""
    component_id: str
    corrosion_present: bool
    definitive_classification_expected: bool


@dataclass
class ExpectedComponentResult:
    """Expected agent classification for a target."""
    component_id: str
    classification: Classification
    unknown_reason: UnknownReason | None
    supporting_evidence_ids: list[str]


@dataclass
class AssociationAdjudication:
    """Evaluator-provided association ground truth."""
    finding_id: str
    association_adjudicated: bool
    association_matches_ground_truth: bool


@dataclass
class EvaluationData:
    """Information reserved for the evaluator and test runner."""
    ground_truth: list[ComponentGroundTruth]
    expected_component_results: list[ExpectedComponentResult]
    expected_inspection_status: InspectionStatus | None
    association_adjudications: list[AssociationAdjudication]
    expected_execution_outcomes: list[ExpectedExecutionOutcome]
    failure_tags: list[str]

@dataclass
class EvaluationCase:
    """One complete inspection evaluation scenario."""
    case_id: str
    description: str
    agent_input: EvaluationAgentInput
    mock_responses: list[MockModelResponse]
    evaluator_data: EvaluationData


class ExpectedExecutionStage(Enum):
    MODEL_INVOKED = "MODEL_INVOKED"
    REJECTED_BEFORE_MODEL = "REJECTED_BEFORE_MODEL"


@dataclass
class ExpectedExecutionOutcome:
    """Expected execution path for one target."""
    component_id: str
    expected_stage: ExpectedExecutionStage
    expected_reason: str | None

