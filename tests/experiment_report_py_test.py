import json
import tempfile
from pathlib import Path

from promptbench_cv.cpp_core_adapter import CppCoreAdapter
from promptbench_cv.evaluation_case_loader import load_evaluation_case
from promptbench_cv.evaluation_runner import evaluate_prompt_comparison
from promptbench_cv.experiment_report import (
    build_experiment_report,
    write_experiment_report,
)


PROJECT_ROOT = Path(__file__).resolve().parents[1]
CASES_DIR = PROJECT_ROOT / "data" / "evaluation" / "cases"


def test_reproducible_experiment_report():
    case_files = sorted(CASES_DIR.glob("TC-*.json"))

    assert len(case_files) == 10

    cases = [
        load_evaluation_case(path)
        for path in case_files
    ]

    result = evaluate_prompt_comparison(
        cases=cases,
        core_adapter=CppCoreAdapter(),
    )

    report = build_experiment_report(
        result=result,
        case_files=case_files,
    )

    assert report["experiment_status"] == "COMPLETED"
    assert report["dataset"]["case_count"] == 10

    assert len(report["dataset"]["sha256"]) == 64
    assert len(report["configuration"]["prompt_hashes"]["B1"]) == 64
    assert len(report["configuration"]["prompt_hashes"]["C1"]) == 64

    assert report["results"]["summary"]["cases_compared"] == 10
    assert report["results"]["summary"]["unchanged_cases"] == 10
    assert report["results"]["summary"]["changed_cases"] == 0

    assert report["results"]["summary"]["aggregate_results_identical"]

    with tempfile.TemporaryDirectory() as temporary_directory:
        json_path, markdown_path = write_experiment_report(
            result=result,
            case_files=case_files,
            output_directory=Path(temporary_directory),
        )

        assert json_path.exists()
        assert markdown_path.exists()

        saved_report = json.loads(
            json_path.read_text(encoding="utf-8")
        )

        saved_markdown = markdown_path.read_text(
            encoding="utf-8"
        )

        assert saved_report["experiment_id"] == report["experiment_id"]
        assert "Aggregate metric comparison" in saved_markdown
        assert "Per-case comparison" in saved_markdown
        assert "Limitations" in saved_markdown
        assert "Conclusion" in saved_markdown

    print("[PASS] Experiment metadata recorded.")
    print("[PASS] Dataset and prompt SHA-256 fingerprints recorded.")
    print("[PASS] Aggregate metrics and per-case results preserved.")
    print("[PASS] JSON report generated and parsed successfully.")
    print("[PASS] Markdown report generated successfully.")
    print("[PASS] Both artifacts share the same experiment identity.")


if __name__ == "__main__":
    test_reproducible_experiment_report()
    print("\nExperiment report tests passed.")

