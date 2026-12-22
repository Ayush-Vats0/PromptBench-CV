from pathlib import Path

from promptbench_cv.cpp_core_adapter import CppCoreAdapter
from promptbench_cv.evaluation_case_loader import load_evaluation_case
from promptbench_cv.evaluation_runner import evaluate_prompt_comparison


PROJECT_ROOT = Path(__file__).resolve().parents[1]
CASES_DIR = PROJECT_ROOT / "data" / "evaluation" / "cases"


def test_paired_prompt_evaluation():
    case_files = sorted(CASES_DIR.glob("TC-*.json"))

    assert len(case_files) == 10, (
        f"Expected 10 evaluation cases, found {len(case_files)}."
    )

    cases = [
        load_evaluation_case(path)
        for path in case_files
    ]

    result = evaluate_prompt_comparison(
        cases=cases,
        core_adapter=CppCoreAdapter(),
    )

    # Both evaluation arms must contain the same cases.
    assert (
        result.baseline_case_results.keys()
        == result.candidate_case_results.keys()
    )

    assert len(result.case_comparisons) == 10

    # All aggregate metrics must be identical because the mock
    # adapter does not use prompt text to generate responses.
    assert (
        result.baseline_aggregate
        == result.candidate_aggregate
    )

    for comparison in result.metric_comparisons.values():
        assert comparison["unchanged"] is True
        assert comparison["value_delta"] == 0 or (
            comparison["value_delta"] is None
        )

    # All individual case results must also be identical.
    for comparison in result.case_comparisons:
        assert comparison["unchanged"] is True
        assert comparison["baseline"] == comparison["candidate"]

    print("[PASS] Both prompt versions evaluated against 10 cases.")
    print("[PASS] Both evaluation arms returned identical aggregate metrics.")
    print("[PASS] All paired case results are identical.")
    print("[PASS] Metric denominators and numerators are preserved.")


if __name__ == "__main__":
    test_paired_prompt_evaluation()
    print("\nPaired prompt evaluation tests passed.")

