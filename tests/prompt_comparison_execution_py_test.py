from pathlib import Path

from promptbench_cv.cpp_core_adapter import CppCoreAdapter
from promptbench_cv.evaluation_case_loader import load_evaluation_case
from promptbench_cv.evaluation_runner import execute_prompt_comparison


PROJECT_ROOT = Path(__file__).resolve().parents[1]
CASES_DIR = PROJECT_ROOT / "data" / "evaluation" / "cases"


def test_b1_and_c1_controlled_execution():
    case_files = sorted(CASES_DIR.glob("TC-*.json"))

    assert case_files, "No evaluation cases found."

    cases = [
        load_evaluation_case(path)
        for path in case_files
    ]

    core_adapter = CppCoreAdapter()

    comparison = execute_prompt_comparison(
        cases=cases,
        core_adapter=core_adapter,
    )

    assert len(comparison.baseline_results) == len(cases)
    assert len(comparison.candidate_results) == len(cases)

    for baseline, candidate in zip(
        comparison.baseline_results,
        comparison.candidate_results,
    ):
        assert baseline.case_id == candidate.case_id

        assert baseline.execution_mismatches == []
        assert candidate.execution_mismatches == []

        assert len(baseline.target_results) == len(
            candidate.target_results
        )

        for baseline_target, candidate_target in zip(
            baseline.target_results,
            candidate.target_results,
        ):
            assert (
                baseline_target.component_id
                == candidate_target.component_id
            )

            assert (
                baseline_target.observed_stage
                == candidate_target.observed_stage
            )

            assert (
                baseline_target.execution_status
                == candidate_target.execution_status
            )

            assert (
                baseline_target.model_invocation_count
                == candidate_target.model_invocation_count
            )

            assert (
                baseline_target.core_result
                == candidate_target.core_result
            )

    print(
        f"[PASS] B1 and C1 executed against {len(cases)} cases."
    )

    print(
        "[PASS] Execution stages, statuses, invocation counts, "
        "and C++ results are identical."
    )


if __name__ == "__main__":
    test_b1_and_c1_controlled_execution()
    print("\nControlled prompt execution tests passed.")

