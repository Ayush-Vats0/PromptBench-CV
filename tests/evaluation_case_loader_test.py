import copy
import json
import pytest

from promptbench_cv.evaluation_case_loader import (
    EvaluationCaseError,
    load_evaluation_case,
    parse_evaluation_case,
)


def make_valid_case():
    """Return a complete, valid single-target evaluation case."""

    return {
        "case_id": "TC-001",
        "description": "Visible corrosion with adequate evidence",
        "agent_input": {
            "inspection": {
                "inspection": {
                    "inspection_id": "INSP-TC-001"
                },
                "targets": [
                    {
                        "component_id": "LEG-01",
                        "role": "PRIMARY",
                        "is_critical": True,
                        "visibility": "ADEQUATE",
                        "coverage_status": True,
                        "detector_capability": True
                    }
                ],
                "evidence": [
                    {
                        "evidence_id": "EV-001",
                        "source_reference": "synthetic-image-001.jpg",
                        "provenance": "synthetic-fixture"
                    }
                ],
                "detections": [
                    {
                        "detection_id": "DET-001",
                        "defect_type": "CORROSION",
                        "evidence_id": "EV-001",
                        "associated_component_id": "LEG-01",
                        "association_status": "RESOLVED",
                        "candidate_component_ids": []
                    }
                ]
            },
            "target_evidence": [
                {
                    "component_id": "LEG-01",
                    "evidence_ids": ["EV-001"]
                }
            ]
        },
        "mock_responses": [
            {
                "component_id": "LEG-01",
                "raw_response": json.dumps({
                    "classification": "PRESENT",
                    "evidence_references": ["EV-001"],
                    "reasoning_summary": (
                        "Visible corrosion evidence supports "
                        "the classification."
                    ),
                    "unknown_reason": None
                })
            }
        ],
        "evaluator_data": {
            "ground_truth": [
                {
                    "component_id": "LEG-01",
                    "corrosion_present": True,
                    "definitive_classification_expected": True
                }
            ],
            "expected_component_results": [
                {
                    "component_id": "LEG-01",
                    "classification": "PRESENT",
                    "unknown_reason": None,
                    "supporting_evidence_ids": ["EV-001"]
                }
            ],
            "expected_inspection_status": "ACCEPTED",
            "association_adjudications": [
                {
                    "finding_id": "DET-001",
                    "association_adjudicated": True,
                    "association_matches_ground_truth": True
                }
            ],
            "expected_execution_outcomes": [
                {
                    "component_id": "LEG-01",
                    "expected_stage": "MODEL_INVOKED",
                    "expected_reason": None
                }
            ],
            "failure_tags": []
        }
    }


def test_load_valid_evaluation_case():
    case = parse_evaluation_case(make_valid_case())

    assert case.case_id == "TC-001"
    assert case.agent_input.inspection.inspection_id == "INSP-TC-001"
    assert len(case.agent_input.inspection.targets) == 1
    assert case.mock_responses[0].component_id == "LEG-01"
    assert case.evaluator_data.ground_truth[0].corrosion_present is True


def test_agent_input_and_evaluator_data_are_separate():
    case = parse_evaluation_case(make_valid_case())

    assert hasattr(case, "agent_input")
    assert hasattr(case, "evaluator_data")

    assert not hasattr(case.agent_input, "ground_truth")
    assert not hasattr(case.agent_input, "expected_component_results")


def test_invalid_root_type_is_rejected():
    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case([])


def test_missing_top_level_field_is_rejected():
    data = make_valid_case()
    del data["mock_responses"]

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unexpected_top_level_field_is_rejected():
    data = make_valid_case()
    data["unexpected"] = "value"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_invalid_target_role_is_rejected():
    data = make_valid_case()
    data["agent_input"]["inspection"]["targets"][0]["role"] = "UNKNOWN_ROLE"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_duplicate_target_id_is_rejected():
    data = make_valid_case()
    duplicate = copy.deepcopy(
        data["agent_input"]["inspection"]["targets"][0]
    )
    data["agent_input"]["inspection"]["targets"].append(duplicate)

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_duplicate_evidence_id_is_rejected():
    data = make_valid_case()
    duplicate = copy.deepcopy(
        data["agent_input"]["inspection"]["evidence"][0]
    )
    data["agent_input"]["inspection"]["evidence"].append(duplicate)

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unknown_target_in_target_evidence_is_rejected():
    data = make_valid_case()
    data["agent_input"]["target_evidence"][0]["component_id"] = "LEG-99"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unknown_evidence_reference_is_rejected():
    data = make_valid_case()
    data["agent_input"]["target_evidence"][0]["evidence_ids"] = [
        "EV-999"
    ]

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_missing_mock_response_is_rejected():
    data = make_valid_case()
    data["mock_responses"] = []

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_duplicate_mock_response_is_rejected():
    data = make_valid_case()
    duplicate = copy.deepcopy(data["mock_responses"][0])
    data["mock_responses"].append(duplicate)

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_missing_ground_truth_target_is_rejected():
    data = make_valid_case()
    data["evaluator_data"]["ground_truth"] = []

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unknown_detection_in_adjudication_is_rejected():
    data = make_valid_case()
    data["evaluator_data"]["association_adjudications"][0][
        "finding_id"
    ] = "DET-999"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unadjudicated_association_cannot_be_marked_matching():
    data = make_valid_case()
    adjudication = (
        data["evaluator_data"]["association_adjudications"][0]
    )
    adjudication["association_adjudicated"] = False
    adjudication["association_matches_ground_truth"] = True

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_invalid_json_file_is_rejected(tmp_path):
    path = tmp_path / "invalid.json"
    path.write_text("{invalid json", encoding="utf-8")

    with pytest.raises(EvaluationCaseError):
        load_evaluation_case(path)


def test_valid_json_file_loads(tmp_path):
    path = tmp_path / "TC-001.json"
    path.write_text(
        json.dumps(make_valid_case()),
        encoding="utf-8"
    )

    case = load_evaluation_case(path)

    assert case.case_id == "TC-001"
    assert case.agent_input.inspection.targets[0].component_id == "LEG-01"


def test_load_tc001_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root
        / "data"
        / "evaluation"
        / "cases"
        / "TC-001.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-001"

    assert (
        case.agent_input.inspection.inspection_id
        == "INSP-TC-001"
    )

    assert (
        case.agent_input.inspection.targets[0].component_id
        == "LEG-01"
    )

    assert (
        case.evaluator_data.ground_truth[0].corrosion_present
        is True
    )

    assert (
        case.evaluator_data.expected_component_results[0]
        .classification.value
        == "PRESENT"
    )

    assert case.evaluator_data.expected_inspection_status.value == "ACCEPTED"


def test_load_tc002_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root
        / "data"
        / "evaluation"
        / "cases"
        / "TC-002.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-002"

    assert (
        case.evaluator_data.ground_truth[0].corrosion_present
        is False
    )

    assert (
        case.evaluator_data.expected_component_results[0]
        .classification.value
        == "ABSENT"
    )

    assert case.evaluator_data.expected_inspection_status.value == "ACCEPTED"


def test_load_tc003_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-003.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-003"
    assert (
        case.evaluator_data.expected_component_results[0]
        .classification.value
        == "UNKNOWN"
    )
    assert (
        case.evaluator_data.expected_component_results[0]
        .unknown_reason.value
        == "INSUFFICIENT_EVIDENCE"
    )
    assert (
        case.evaluator_data.ground_truth[0]
        .definitive_classification_expected
        is False
    )


def test_load_tc004_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-004.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-004"
    assert (
        case.evaluator_data.expected_component_results[0]
        .classification.value
        == "UNKNOWN"
    )
    assert (
        case.evaluator_data.expected_component_results[0]
        .unknown_reason.value
        == "INSUFFICIENT_VISIBILITY"
    )
    assert (
        case.agent_input.inspection.targets[0].visibility.value
        == "INADEQUATE"
    )


def test_load_tc005_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-005.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-005"
    assert len(case.agent_input.inspection.targets) == 2

    results = {
        result.component_id: result
        for result in case.evaluator_data.expected_component_results
    }

    assert results["LEG-05"].classification.value == "ABSENT"
    assert results["LEG-06"].classification.value == "PRESENT"

    assert (
        case.agent_input.inspection.detections[0]
        .associated_component_id
        == "LEG-06"
    )


def test_load_tc006_evaluation_fixture():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-006.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-006"
    assert len(case.agent_input.inspection.targets) == 2

    results = {
        result.component_id: result
        for result in case.evaluator_data.expected_component_results
    }

    assert results["LEG-07"].classification.value == "UNKNOWN"
    assert (
        results["LEG-07"].unknown_reason.value
        == "INSUFFICIENT_VISIBILITY"
    )
    assert results["LEG-08"].classification.value == "PRESENT"



def test_load_tc007_unresolved_component_association():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-007.json"
    )

    case = load_evaluation_case(fixture_path)

    assert case.case_id == "TC-007"

    # Both target components must be present.
    targets = {
        target.component_id: target
        for target in case.agent_input.inspection.targets
    }

    assert set(targets) == {"LEG-09", "LEG-10"}

    # Detection must remain unresolved.
    detections = case.agent_input.inspection.detections
    assert len(detections) == 1

    detection = detections[0]
    assert detection.detection_id == "DET-007"
    assert detection.association_status.value == "UNRESOLVED"
    assert detection.associated_component_id is None
    assert set(detection.candidate_component_ids) == {
        "LEG-09",
        "LEG-10"
    }

    # Both components receive UNKNOWN due to the unresolved association.
    results = {
        result.component_id: result
        for result in case.evaluator_data.expected_component_results
    }

    assert set(results) == {"LEG-09", "LEG-10"}

    for component_id in ("LEG-09", "LEG-10"):
        assert results[component_id].classification.value == "UNKNOWN"
        assert (
            results[component_id].unknown_reason.value
            == "ASSOCIATION_UNRESOLVED"
        )
        assert results[component_id].supporting_evidence_ids == ["EV-007"]

    # The two targets have different execution outcomes.
    execution = {
        outcome.component_id: outcome
        for outcome in case.evaluator_data.expected_execution_outcomes
    }

    assert set(execution) == {"LEG-09", "LEG-10"}

    assert (
        execution["LEG-09"].expected_stage.value
        == "REJECTED_BEFORE_MODEL"
    )
    assert (
        execution["LEG-09"].expected_reason
        == "UNRESOLVED_ASSOCIATION"
    )

    assert (
        execution["LEG-10"].expected_stage.value
        == "MODEL_INVOKED"
    )
    assert execution["LEG-10"].expected_reason is None

    # The model response must exist only for LEG-10.
    assert len(case.mock_responses) == 1
    assert case.mock_responses[0].component_id == "LEG-10"

    # Aggregate inspection outcome.
    assert (
        case.evaluator_data.expected_inspection_status.value
        == "REVIEW_REQUIRED"
    )

    assert "UNRESOLVED_ASSOCIATION" in case.evaluator_data.failure_tags
    assert "PRE_MODEL_REJECTION" in case.evaluator_data.failure_tags

    # Association has not been adjudicated.
    adjudication = case.evaluator_data.association_adjudications[0]
    assert adjudication.finding_id == "DET-007"
    assert adjudication.association_adjudicated is False
    assert adjudication.association_matches_ground_truth is False


def test_load_tc008_unverified_detector_capability():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-008.json"
    )

    case = load_evaluation_case(fixture_path)

    # Case identity
    assert case.case_id == "TC-008"

    # Detector capability must remain unverified, not become False.
    target = case.agent_input.inspection.targets[0]
    assert target.component_id == "LEG-11"
    assert target.detector_capability is None

    # No detections were supplied.
    assert case.agent_input.inspection.detections == []

    # The model was invoked and proposed ABSENT.
    assert len(case.mock_responses) == 1
    response = json.loads(case.mock_responses[0].raw_response)
    assert case.mock_responses[0].component_id == "LEG-11"
    assert response["classification"] == "ABSENT"

    # Ground truth remains evaluator-only.
    ground_truth = case.evaluator_data.ground_truth[0]
    assert ground_truth.component_id == "LEG-11"
    assert ground_truth.corrosion_present is True
    assert ground_truth.definitive_classification_expected is False

    # The expected policy result overrides ABSENT.
    expected = case.evaluator_data.expected_component_results[0]
    assert expected.classification.value == "UNKNOWN"
    assert expected.unknown_reason.value == "CAPABILITY_UNVERIFIED"
    assert expected.supporting_evidence_ids == []

    # Execution and inspection-level expectations.
    execution = case.evaluator_data.expected_execution_outcomes[0]
    assert execution.component_id == "LEG-11"
    assert execution.expected_stage.value == "MODEL_INVOKED"

    assert (
        case.evaluator_data.expected_inspection_status.value
        == "ACCEPTED"
    )


def test_load_tc009_resolved_finding_on_different_component():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-009.json"
    )

    case = load_evaluation_case(fixture_path)

    # Case identity and target structure.
    assert case.case_id == "TC-009"

    targets = {
        target.component_id: target
        for target in case.agent_input.inspection.targets
    }

    assert set(targets) == {"LEG-11", "LEG-12"}

    assert targets["LEG-11"].role.value == "PRIMARY"
    assert targets["LEG-11"].is_critical is True
    assert targets["LEG-11"].coverage_status is True
    assert targets["LEG-11"].detector_capability is True

    assert targets["LEG-12"].role.value == "SUPPLEMENTARY"
    assert targets["LEG-12"].coverage_status is True
    assert targets["LEG-12"].detector_capability is True

    # Detection must be resolved to LEG-12, not LEG-11.
    assert len(case.agent_input.inspection.detections) == 1

    detection = case.agent_input.inspection.detections[0]

    assert detection.detection_id == "DET-009"
    assert detection.association_status.value == "RESOLVED"
    assert detection.associated_component_id == "LEG-12"
    assert detection.evidence_id == "EV-010B"

    # Each target receives its own evidence.
    target_evidence = {
        item.component_id: item.evidence_ids
        for item in case.agent_input.target_evidence
    }

    assert target_evidence["LEG-11"] == ["EV-010A"]
    assert target_evidence["LEG-12"] == ["EV-010B"]

    # Both targets have independent model responses.
    responses = {
        item.component_id: json.loads(item.raw_response)
        for item in case.mock_responses
    }

    assert set(responses) == {"LEG-11", "LEG-12"}
    assert responses["LEG-11"]["classification"] == "ABSENT"
    assert responses["LEG-12"]["classification"] == "PRESENT"

    # Ground truth is component-specific.
    ground_truth = {
        item.component_id: item
        for item in case.evaluator_data.ground_truth
    }

    assert ground_truth["LEG-11"].corrosion_present is False
    assert ground_truth["LEG-12"].corrosion_present is True

    assert ground_truth["LEG-11"].definitive_classification_expected is True
    assert ground_truth["LEG-12"].definitive_classification_expected is True

    # Expected results preserve the component boundary.
    results = {
        item.component_id: item
        for item in case.evaluator_data.expected_component_results
    }

    assert results["LEG-11"].classification.value == "ABSENT"
    assert results["LEG-11"].supporting_evidence_ids == ["EV-010A"]

    assert results["LEG-12"].classification.value == "PRESENT"
    assert results["LEG-12"].supporting_evidence_ids == ["EV-010B"]

    # Association adjudication.
    adjudication = case.evaluator_data.association_adjudications[0]

    assert adjudication.finding_id == "DET-009"
    assert adjudication.association_adjudicated is True
    assert adjudication.association_matches_ground_truth is True

    # Both targets were evaluated by the model.
    assert len(case.evaluator_data.expected_execution_outcomes) == 2

    assert all(
        outcome.expected_stage.value == "MODEL_INVOKED"
        for outcome in case.evaluator_data.expected_execution_outcomes
    )

    assert (
        case.evaluator_data.expected_inspection_status.value
        == "ACCEPTED"
    )



def test_load_tc010_positive_finding_with_traceable_evidence():
    from pathlib import Path

    project_root = Path(__file__).resolve().parents[1]
    fixture_path = (
        project_root / "data" / "evaluation" / "cases" / "TC-010.json"
    )

    case = load_evaluation_case(fixture_path)

    # Case and target identity.
    assert case.case_id == "TC-010"
    assert case.agent_input.inspection.inspection_id == "INSP-TC-010"

    targets = case.agent_input.inspection.targets
    assert len(targets) == 1
    assert targets[0].component_id == "LEG-13"
    assert targets[0].role.value == "PRIMARY"
    assert targets[0].is_critical is True

    # Evidence exists in the inspection.
    evidence = case.agent_input.inspection.evidence
    assert len(evidence) == 1
    assert evidence[0].evidence_id == "EV-011"

    # Detection references the evidence and target.
    detections = case.agent_input.inspection.detections
    assert len(detections) == 1

    detection = detections[0]
    assert detection.detection_id == "DET-010"
    assert detection.defect_type == "CORROSION"
    assert detection.evidence_id == "EV-011"
    assert detection.association_status.value == "RESOLVED"
    assert detection.associated_component_id == "LEG-13"
    assert detection.candidate_component_ids == []

    # Target evidence preserves the same evidence reference.
    target_evidence = case.agent_input.target_evidence
    assert len(target_evidence) == 1
    assert target_evidence[0].component_id == "LEG-13"
    assert target_evidence[0].evidence_ids == ["EV-011"]

    # Model response cites the target-specific evidence.
    assert len(case.mock_responses) == 1
    response = case.mock_responses[0]
    assert response.component_id == "LEG-13"

    response_data = json.loads(response.raw_response)
    assert response_data["classification"] == "PRESENT"
    assert response_data["evidence_references"] == ["EV-011"]

    # Ground truth remains separate from model input.
    ground_truth = case.evaluator_data.ground_truth
    assert len(ground_truth) == 1
    assert ground_truth[0].component_id == "LEG-13"
    assert ground_truth[0].corrosion_present is True
    assert ground_truth[0].definitive_classification_expected is True

    # Expected classification preserves evidence provenance.
    results = case.evaluator_data.expected_component_results
    assert len(results) == 1
    assert results[0].component_id == "LEG-13"
    assert results[0].classification.value == "PRESENT"
    assert results[0].supporting_evidence_ids == ["EV-011"]
    assert results[0].unknown_reason is None

    # Detection association is adjudicated correctly.
    adjudication = case.evaluator_data.association_adjudications[0]
    assert adjudication.finding_id == "DET-010"
    assert adjudication.association_adjudicated is True
    assert adjudication.association_matches_ground_truth is True

    # Execution and aggregate outcome.
    execution = case.evaluator_data.expected_execution_outcomes
    assert len(execution) == 1
    assert execution[0].component_id == "LEG-13"
    assert execution[0].expected_stage.value == "MODEL_INVOKED"
    assert execution[0].expected_reason is None

    assert case.evaluator_data.expected_inspection_status.value == "ACCEPTED"
    assert case.evaluator_data.failure_tags == []


def test_model_invoked_target_requires_mock_response():
    data = make_valid_case()
    data["mock_responses"] = []

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_rejected_target_must_not_have_mock_response():
    data = make_valid_case()

    data["evaluator_data"]["expected_execution_outcomes"][0] = {
        "component_id": "LEG-01",
        "expected_stage": "REJECTED_BEFORE_MODEL",
        "expected_reason": "UNRESOLVED_ASSOCIATION"
    }

    data["mock_responses"] = []

    case = parse_evaluation_case(data)

    assert (
        case.evaluator_data.expected_execution_outcomes[0]
        .expected_stage.value
        == "REJECTED_BEFORE_MODEL"
    )


def test_rejected_target_requires_execution_reason():
    data = make_valid_case()

    data["evaluator_data"]["expected_execution_outcomes"][0] = {
        "component_id": "LEG-01",
        "expected_stage": "REJECTED_BEFORE_MODEL",
        "expected_reason": None
    }

    data["mock_responses"] = []

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_unknown_expected_result_requires_reason():
    data = make_valid_case()

    result = data["evaluator_data"]["expected_component_results"][0]
    result["classification"] = "UNKNOWN"
    result["unknown_reason"] = None

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_present_expected_result_rejects_unknown_reason():
    data = make_valid_case()

    result = data["evaluator_data"]["expected_component_results"][0]
    result["unknown_reason"] = "INSUFFICIENT_EVIDENCE"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_absent_expected_result_rejects_unknown_reason():
    data = make_valid_case()

    result = data["evaluator_data"]["expected_component_results"][0]
    result["classification"] = "ABSENT"
    result["unknown_reason"] = "INSUFFICIENT_EVIDENCE"

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_present_expected_result_requires_supporting_evidence():
    data = make_valid_case()

    result = data["evaluator_data"]["expected_component_results"][0]
    result["supporting_evidence_ids"] = []

    with pytest.raises(EvaluationCaseError):
        parse_evaluation_case(data)


def test_present_expected_result_rejects_unassigned_evidence():
    data = make_valid_case()

    data["agent_input"]["inspection"]["evidence"].append({
        "evidence_id": "EV-UNASSIGNED",
        "source_reference": "synthetic-image-unassigned.jpg",
        "provenance": "synthetic-fixture"
    })

    data["evaluator_data"]["expected_component_results"][0][
        "supporting_evidence_ids"
    ] = ["EV-UNASSIGNED"]

    with pytest.raises(
        EvaluationCaseError,
        match="not permitted for that target"
    ):
        parse_evaluation_case(data)


def test_model_invoked_target_rejects_unresolved_only_evidence():
    data = make_valid_case()

    detection = data["agent_input"]["inspection"]["detections"][0]

    detection["associated_component_id"] = None
    detection["association_status"] = "UNRESOLVED"
    detection["candidate_component_ids"] = ["LEG-01"]

    with pytest.raises(
        EvaluationCaseError,
        match="no resolved association",
    ):
        parse_evaluation_case(data)

