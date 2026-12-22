from .evidence_eligibility import find_ineligible_evidence_id
import json
from pathlib import Path

from .models import (
    AssociationStatus,
    Classification,
    Detection,
    Evidence,
    Inspection,
    InspectionStatus,
    TargetComponent,
    TargetRole,
    UnknownReason,
    VisibilityStatus,
)

from .evaluation_models import (
    AssociationAdjudication,
    ComponentGroundTruth,
    EvaluationAgentInput,
    EvaluationCase,
    EvaluationData,
    EvaluationTargetInput,
    ExpectedComponentResult,
    ExpectedExecutionOutcome,
    ExpectedExecutionStage,
    MockModelResponse,
)


class EvaluationCaseError(ValueError):
    """Raised when an evaluation case is malformed or inconsistent."""


def _require_object(value, field):
    if not isinstance(value, dict):
        raise EvaluationCaseError(f"{field} must be an object.")
    return value


def _require_list(value, field):
    if not isinstance(value, list):
        raise EvaluationCaseError(f"{field} must be a list.")
    return value


def _require_string(value, field):
    if not isinstance(value, str) or not value.strip():
        raise EvaluationCaseError(
            f"{field} must be a non-empty string."
        )
    return value


def _require_bool(value, field):
    if not isinstance(value, bool):
        raise EvaluationCaseError(f"{field} must be a boolean.")
    return value


def _require_keys(data, expected, field):
    actual = set(data.keys())

    if actual != set(expected):
        missing = set(expected) - actual
        unexpected = actual - set(expected)

        raise EvaluationCaseError(
            f"{field} has invalid fields. "
            f"Missing: {sorted(missing)}; "
            f"unexpected: {sorted(unexpected)}."
        )


def _parse_enum(enum_type, value, field):
    try:
        return enum_type(value)
    except (ValueError, TypeError):
        raise EvaluationCaseError(
            f"{field} contains an invalid value: {value!r}."
        )


def _parse_string_list(value, field):
    items = _require_list(value, field)
    result = [
        _require_string(item, f"{field}[{index}]")
        for index, item in enumerate(items)
    ]

    if len(result) != len(set(result)):
        raise EvaluationCaseError(
            f"{field} contains duplicate values."
        )

    return result


def _parse_inspection(data):
    data = _require_object(data, "agent_input.inspection")

    _require_keys(
        data,
        {"inspection", "targets", "evidence", "detections"},
        "agent_input.inspection",
    )

    header = _require_object(
        data["inspection"],
        "agent_input.inspection.inspection",
    )
    _require_keys(
        header,
        {"inspection_id"},
        "agent_input.inspection.inspection",
    )

    inspection_id = _require_string(
        header["inspection_id"],
        "inspection_id",
    )

    targets = []
    for index, item in enumerate(
        _require_list(data["targets"], "targets")
    ):
        field = f"targets[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "component_id",
                "role",
                "is_critical",
                "visibility",
                "coverage_status",
                "detector_capability",
            },
            field,
        )

        coverage = item["coverage_status"]
        if coverage is not None:
            coverage = _require_bool(coverage, f"{field}.coverage_status")

        capability = item["detector_capability"]
        if capability is not None:
            capability = _require_bool(
                capability,
                f"{field}.detector_capability",
            )

        targets.append(
            TargetComponent(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                role=_parse_enum(
                    TargetRole, item["role"], f"{field}.role"
                ),
                is_critical=_require_bool(
                    item["is_critical"],
                    f"{field}.is_critical",
                ),
                visibility=_parse_enum(
                    VisibilityStatus,
                    item["visibility"],
                    f"{field}.visibility",
                ),
                coverage_status=coverage,
                detector_capability=capability,
            )
        )

    evidence = []
    for index, item in enumerate(
        _require_list(data["evidence"], "evidence")
    ):
        field = f"evidence[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {"evidence_id", "source_reference", "provenance"},
            field,
        )

        evidence.append(
            Evidence(
                evidence_id=_require_string(
                    item["evidence_id"], f"{field}.evidence_id"
                ),
                source_reference=_require_string(
                    item["source_reference"],
                    f"{field}.source_reference",
                ),
                provenance=_require_string(
                    item["provenance"], f"{field}.provenance"
                ),
            )
        )

    detections = []
    for index, item in enumerate(
        _require_list(data["detections"], "detections")
    ):
        field = f"detections[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "detection_id",
                "defect_type",
                "evidence_id",
                "associated_component_id",
                "association_status",
                "candidate_component_ids",
            },
            field,
        )

        associated_id = item["associated_component_id"]
        if associated_id is not None:
            associated_id = _require_string(
                associated_id,
                f"{field}.associated_component_id",
            )

        detections.append(
            Detection(
                detection_id=_require_string(
                    item["detection_id"], f"{field}.detection_id"
                ),
                defect_type=_require_string(
                    item["defect_type"], f"{field}.defect_type"
                ),
                evidence_id=_require_string(
                    item["evidence_id"], f"{field}.evidence_id"
                ),
                associated_component_id=associated_id,
                association_status=_parse_enum(
                    AssociationStatus,
                    item["association_status"],
                    f"{field}.association_status",
                ),
                candidate_component_ids=_parse_string_list(
                    item["candidate_component_ids"],
                    f"{field}.candidate_component_ids",
                ),
            )
        )

    inspection = Inspection(
        inspection_id=inspection_id,
        targets=targets,
        evidence=evidence,
        detections=detections,
    )

    _require_unique(
        [target.component_id for target in targets],
        "target component IDs",
    )
    _require_unique(
        [item.evidence_id for item in evidence],
        "evidence IDs",
    )
    _require_unique(
        [item.detection_id for item in detections],
        "detection IDs",
    )

    return inspection

def parse_inspection_data(data):
    """Parse an inspection JSON object into an Inspection record."""

    return _parse_inspection(data)


def _require_unique(values, field):
    if len(values) != len(set(values)):
        raise EvaluationCaseError(f"Duplicate {field} found.")


def parse_evaluation_case(data):
    data = _require_object(data, "evaluation case")

    _require_keys(
        data,
        {
            "case_id",
            "description",
            "agent_input",
            "mock_responses",
            "evaluator_data",
        },
        "evaluation case",
    )

    case_id = _require_string(data["case_id"], "case_id")
    description = _require_string(
        data["description"], "description"
    )

    agent_data = _require_object(
        data["agent_input"], "agent_input"
    )
    _require_keys(
        agent_data,
        {"inspection", "target_evidence"},
        "agent_input",
    )

    inspection = _parse_inspection(agent_data["inspection"])

    target_evidence = []
    for index, item in enumerate(
        _require_list(
            agent_data["target_evidence"],
            "agent_input.target_evidence",
        )
    ):
        field = f"agent_input.target_evidence[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {"component_id", "evidence_ids"},
            field,
        )

        target_evidence.append(
            EvaluationTargetInput(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                evidence_ids=_parse_string_list(
                    item["evidence_ids"],
                    f"{field}.evidence_ids",
                ),
            )
        )

    mock_responses = []
    for index, item in enumerate(
        _require_list(data["mock_responses"], "mock_responses")
    ):
        field = f"mock_responses[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {"component_id", "raw_response"},
            field,
        )

        mock_responses.append(
            MockModelResponse(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                raw_response=_require_string(
                    item["raw_response"],
                    f"{field}.raw_response",
                ),
            )
        )

    evaluator = _require_object(
        data["evaluator_data"], "evaluator_data"
    )
    _require_keys(
        evaluator,
        {
            "ground_truth",
            "expected_component_results",
            "expected_inspection_status",
            "association_adjudications",
            "expected_execution_outcomes",
            "failure_tags",
        },
        "evaluator_data",
    )

    ground_truth = []
    for index, item in enumerate(
        _require_list(evaluator["ground_truth"], "ground_truth")
    ):
        field = f"ground_truth[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "component_id",
                "corrosion_present",
                "definitive_classification_expected",
            },
            field,
        )

        ground_truth.append(
            ComponentGroundTruth(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                corrosion_present=_require_bool(
                    item["corrosion_present"],
                    f"{field}.corrosion_present",
                ),
                definitive_classification_expected=_require_bool(
                    item["definitive_classification_expected"],
                    f"{field}.definitive_classification_expected",
                ),
            )
        )

    expected_results = []
    for index, item in enumerate(
        _require_list(
            evaluator["expected_component_results"],
            "expected_component_results",
        )
    ):
        field = f"expected_component_results[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "component_id",
                "classification",
                "unknown_reason",
                "supporting_evidence_ids",
            },
            field,
        )

        reason_value = item["unknown_reason"]
        reason = (
            None
            if reason_value is None
            else _parse_enum(
                UnknownReason,
                reason_value,
                f"{field}.unknown_reason",
            )
        )

        expected_results.append(
            ExpectedComponentResult(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                classification=_parse_enum(
                    Classification,
                    item["classification"],
                    f"{field}.classification",
                ),
                unknown_reason=reason,
                supporting_evidence_ids=_parse_string_list(
                    item["supporting_evidence_ids"],
                    f"{field}.supporting_evidence_ids",
                ),
            )
        )

    status_value = evaluator["expected_inspection_status"]
    expected_status = (
        None
        if status_value is None
        else _parse_enum(
            InspectionStatus,
            status_value,
            "expected_inspection_status",
        )
    )

    adjudications = []
    for index, item in enumerate(
        _require_list(
            evaluator["association_adjudications"],
            "association_adjudications",
        )
    ):
        field = f"association_adjudications[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "finding_id",
                "association_adjudicated",
                "association_matches_ground_truth",
            },
            field,
        )

        adjudications.append(
            AssociationAdjudication(
                finding_id=_require_string(
                    item["finding_id"], f"{field}.finding_id"
                ),
                association_adjudicated=_require_bool(
                    item["association_adjudicated"],
                    f"{field}.association_adjudicated",
                ),
                association_matches_ground_truth=_require_bool(
                    item["association_matches_ground_truth"],
                    f"{field}.association_matches_ground_truth",
                ),
            )
        )

    execution_outcomes = []

    for index, item in enumerate(
        _require_list(
            evaluator["expected_execution_outcomes"],
            "expected_execution_outcomes",
        )
    ):
        field = f"expected_execution_outcomes[{index}]"
        item = _require_object(item, field)

        _require_keys(
            item,
            {
                "component_id",
                "expected_stage",
                "expected_reason",
            },
            field,
        )

        reason = item["expected_reason"]
        if reason is not None:
            reason = _require_string(
                reason,
                f"{field}.expected_reason",
            )

        execution_outcomes.append(
            ExpectedExecutionOutcome(
                component_id=_require_string(
                    item["component_id"],
                    f"{field}.component_id",
                ),
                expected_stage=_parse_enum(
                    ExpectedExecutionStage,
                    item["expected_stage"],
                    f"{field}.expected_stage",
                ),
                expected_reason=reason,
            )
        )


    failure_tags = _parse_string_list(
        evaluator["failure_tags"],
        "failure_tags",
    )

    case = EvaluationCase(
    case_id=case_id,
    description=description,
    agent_input=EvaluationAgentInput(
        inspection=inspection,
        target_evidence=target_evidence,
    ),
    mock_responses=mock_responses,
    evaluator_data=EvaluationData(
        ground_truth=ground_truth,
        expected_component_results=expected_results,
        expected_inspection_status=expected_status,
        association_adjudications=adjudications,
        expected_execution_outcomes=execution_outcomes,
        failure_tags=failure_tags,
    ),
  )

    _validate_case_references(case)

    return case


def _validate_case_references(case):
    inspection = case.agent_input.inspection

    target_ids = {
        target.component_id for target in inspection.targets
    }
    evidence_ids = {
        evidence.evidence_id for evidence in inspection.evidence
    }
    detection_ids = {
        detection.detection_id for detection in inspection.detections
    }

    target_input_ids = [
        item.component_id
        for item in case.agent_input.target_evidence
    ]
    response_ids = [
        item.component_id
        for item in case.mock_responses
    ]
    ground_truth_ids = [
        item.component_id
        for item in case.evaluator_data.ground_truth
    ]
    expected_ids = [
        item.component_id
        for item in case.evaluator_data.expected_component_results
    ]
    adjudication_ids = [
        item.finding_id
        for item in case.evaluator_data.association_adjudications
    ]

    execution_outcome_ids = [
        item.component_id
        for item in case.evaluator_data.expected_execution_outcomes
    ]

    for values, field in (
        (target_input_ids, "target_evidence component IDs"),
        (response_ids, "mock response component IDs"),
        (ground_truth_ids, "ground-truth component IDs"),
        (expected_ids, "expected-result component IDs"),
        (adjudication_ids, "association adjudication finding IDs"),
        (execution_outcome_ids, "execution outcome component IDs"),
    ):
        _require_unique(values, field)

    if set(target_input_ids) != target_ids:
        raise EvaluationCaseError(
            "target_evidence must contain exactly one record "
            "for every inspection target."
        )

    expected_model_targets = {
        item.component_id
        for item in case.evaluator_data.expected_execution_outcomes
        if item.expected_stage == ExpectedExecutionStage.MODEL_INVOKED
    }

    actual_response_targets = set(response_ids)

    if actual_response_targets != expected_model_targets:
        raise EvaluationCaseError(
            "mock_responses must contain exactly one response "
            "for every target expected to reach the model, "
            "and no response for targets rejected before model invocation."
        )

    actual_response_targets = set(response_ids)

    if actual_response_targets != expected_model_targets:
         raise EvaluationCaseError(
             "mock_responses must contain exactly one response "
             "for every target expected to reach the model, "
             "and no response for targets rejected before model invocation."
    )

    if set(ground_truth_ids) != target_ids:
        raise EvaluationCaseError(
            "ground_truth must contain exactly one record "
            "for every inspection target."
        )

    if set(expected_ids) != target_ids:
        raise EvaluationCaseError(
            "expected_component_results must contain exactly "
            "one record for every inspection target."
        )

    if set(execution_outcome_ids) != target_ids:
        raise EvaluationCaseError(
            "expected_execution_outcomes must contain exactly "
            "one record for every inspection target."
        )

    for item in case.agent_input.target_evidence:
        unknown_evidence = set(item.evidence_ids) - evidence_ids
        if unknown_evidence:
            raise EvaluationCaseError(
                f"Target {item.component_id} references unknown "
                f"evidence IDs: {sorted(unknown_evidence)}."
            )


    target_evidence_by_component = {
        item.component_id: set(item.evidence_ids)
        for item in case.agent_input.target_evidence
    }

    for item in case.evaluator_data.expected_component_results:
        if item.classification == Classification.UNKNOWN:
            if item.unknown_reason is None:
                raise EvaluationCaseError(
                    f"UNKNOWN expected result for {item.component_id} "
                    "must have an unknown reason."
                )

        elif item.unknown_reason is not None:
            raise EvaluationCaseError(
                f"Non-UNKNOWN expected result for {item.component_id} "
                "must not have an unknown reason."
            )

        if (
            item.classification == Classification.PRESENT
            and not item.supporting_evidence_ids
        ):
            raise EvaluationCaseError(
                f"PRESENT expected result for {item.component_id} "
                "must contain supporting evidence."
            )

        unknown_evidence = (
            set(item.supporting_evidence_ids) - evidence_ids
        )

        if unknown_evidence:
            raise EvaluationCaseError(
                f"Expected result for {item.component_id} references "
                f"unknown evidence IDs: {sorted(unknown_evidence)}."
            )

        permitted_evidence = set(
            target_evidence_by_component[item.component_id]
        )

        if item.classification == Classification.UNKNOWN:
            for detection in inspection.detections:
                if (
                    detection.association_status
                    == AssociationStatus.UNRESOLVED
                    and item.component_id
                    in detection.candidate_component_ids
                ):
                    permitted_evidence.add(detection.evidence_id)

        invalid_evidence = (
            set(item.supporting_evidence_ids) - permitted_evidence
        )

        if invalid_evidence:
            raise EvaluationCaseError(
                f"Expected result for {item.component_id} references "
                f"evidence not permitted for that target: "
                f"{sorted(invalid_evidence)}."
            )

    for item in case.evaluator_data.association_adjudications:
        if item.finding_id not in detection_ids:
            raise EvaluationCaseError(
                f"Association adjudication references unknown "
                f"detection ID: {item.finding_id}."
            )

        if (
            not item.association_adjudicated
            and item.association_matches_ground_truth
        ):
            raise EvaluationCaseError(
                f"Unadjudicated finding {item.finding_id} "
                "cannot be marked as matching ground truth."
            )

    for detection in inspection.detections:
        if detection.evidence_id not in evidence_ids:
            raise EvaluationCaseError(
                f"Detection {detection.detection_id} references "
                f"unknown evidence ID: {detection.evidence_id}."
            )

        if (
            detection.associated_component_id is not None
            and detection.associated_component_id not in target_ids
        ):
            raise EvaluationCaseError(
                f"Detection {detection.detection_id} references "
                f"unknown component ID: "
                f"{detection.associated_component_id}."
            )

        unknown_candidates = (
            set(detection.candidate_component_ids) - target_ids
        )
        if unknown_candidates:
            raise EvaluationCaseError(
                f"Detection {detection.detection_id} contains "
                f"unknown candidate component IDs: "
                f"{sorted(unknown_candidates)}."
            )

    for item in case.evaluator_data.expected_execution_outcomes:
        if (
            item.expected_stage == ExpectedExecutionStage.MODEL_INVOKED
            and item.expected_reason is not None
        ):
            raise EvaluationCaseError(
                f"Model-invoked target {item.component_id} "
                "must not have an execution rejection reason."
            )

        if (
            item.expected_stage == ExpectedExecutionStage.REJECTED_BEFORE_MODEL
            and not item.expected_reason
        ):
            raise EvaluationCaseError(
                f"Rejected target {item.component_id} "
                "must have an execution rejection reason."
            )

        if item.expected_stage == ExpectedExecutionStage.MODEL_INVOKED:
            ineligible_evidence_id = find_ineligible_evidence_id(
                inspection=inspection,
                component_id=item.component_id,
                evidence_ids=sorted(
                    target_evidence_by_component[item.component_id]
                ),
            )

            if ineligible_evidence_id is not None:
                raise EvaluationCaseError(
                    f"Model-invoked target {item.component_id} "
                    f"contains evidence {ineligible_evidence_id} "
                    "that has no resolved association with the target."
                )


def load_evaluation_case(path):
    path = Path(path)

    try:
        with path.open("r", encoding="utf-8") as file:
            data = json.load(file)
    except json.JSONDecodeError as exc:
        raise EvaluationCaseError(
            f"Invalid JSON in evaluation case: {path}"
        ) from exc
    except OSError as exc:
        raise EvaluationCaseError(
            f"Could not read evaluation case: {path}"
        ) from exc

    return parse_evaluation_case(data)

