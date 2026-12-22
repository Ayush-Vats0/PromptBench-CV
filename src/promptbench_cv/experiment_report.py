import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path

from .prompt_templates import (
    PromptVersion,
    get_prompt_instructions,
)


def _sha256_bytes(content: bytes) -> str:
    return hashlib.sha256(content).hexdigest()


def _dataset_fingerprint(case_files: list[Path]) -> str:
    """Fingerprint the exact evaluation files used in the experiment."""

    digest = hashlib.sha256()

    for path in sorted(case_files, key=lambda item: item.name):
        digest.update(path.name.encode("utf-8"))
        digest.update(b"\0")
        digest.update(path.read_bytes())
        digest.update(b"\0")

    return digest.hexdigest()


def build_experiment_report(
    result,
    case_files: list[Path],
) -> dict:
    """Build a machine-readable record of a B1 versus C1 experiment."""

    timestamp = datetime.now(timezone.utc)
    timestamp_text = timestamp.isoformat()

    baseline_hash = _sha256_bytes(
        get_prompt_instructions(PromptVersion.B1).encode("utf-8")
    )

    candidate_hash = _sha256_bytes(
        get_prompt_instructions(PromptVersion.C1).encode("utf-8")
    )

    unchanged_cases = sum(
        1 for item in result.case_comparisons
        if item["unchanged"]
    )

    changed_cases = len(result.case_comparisons) - unchanged_cases

    aggregate_identical = (
        result.baseline_aggregate == result.candidate_aggregate
    )

    return {
        "experiment_id": (
            "prompt-comparison-"
            + timestamp.strftime("%Y%m%dT%H%M%SZ")
        ),
        "created_at_utc": timestamp_text,
        "experiment_status": "COMPLETED",
        "experiment": {
            "name": "Baseline B1 versus Candidate C1",
            "objective": (
                "Evaluate whether stricter output-contract instructions "
                "change evaluation outcomes under controlled conditions."
            ),
            "hypothesis": (
                "C1's explicit JSON and evidence-reference requirements "
                "may reduce format noncompliance and unsupported evidence "
                "references when used with a model that follows prompt "
                "instructions."
            ),
            "baseline_prompt": "B1",
            "candidate_prompt": "C1",
        },
        "dataset": {
            "case_count": len(case_files),
            "case_ids": [
                path.stem
                for path in sorted(case_files, key=lambda item: item.name)
            ],
            "sha256": _dataset_fingerprint(case_files),
        },
        "configuration": {
            "model_adapter": "Deterministic MockModelAdapter",
            "model_response_source": (
                "Fixed responses supplied by evaluation-case fixtures"
            ),
            "response_sampling": "Not applicable",
            "validator_version": (
                "Repository implementation; not separately versioned in V1"
            ),
            "decision_policy_version": (
                "Repository implementation; not separately versioned in V1"
            ),
            "evaluation_engine": "C++ evaluation engine via CppCoreAdapter",
            "prompt_hashes": {
                "B1": baseline_hash,
                "C1": candidate_hash,
            },
        },
        "results": {
            "baseline_aggregate": result.baseline_aggregate,
            "candidate_aggregate": result.candidate_aggregate,
            "metric_comparisons": result.metric_comparisons,
            "case_comparisons": result.case_comparisons,
            "summary": {
                "cases_compared": len(result.case_comparisons),
                "unchanged_cases": unchanged_cases,
                "changed_cases": changed_cases,
                "aggregate_results_identical": aggregate_identical,
            },
        },
        "limitations": [
            (
                "The deterministic mock adapter returns fixed responses "
                "independently of prompt text."
            ),
            (
                "This experiment validates comparison infrastructure and "
                "reproducibility; it does not measure actual prompt-quality "
                "or model-behaviour improvement."
            ),
            (
                "The evaluation dataset is small and synthetic and does not "
                "establish field performance or statistical generalization."
            ),
        ],
        "conclusion": (
            "No prompt-quality improvement can be established from this "
            "mock-based experiment. B1 and C1 produced identical results "
            "because the mock adapter does not condition its responses "
            "on prompt content."
        ),
    }


def render_experiment_markdown(report: dict) -> str:
    """Render a human-readable Markdown experiment report."""

    experiment = report["experiment"]
    dataset = report["dataset"]
    configuration = report["configuration"]
    results = report["results"]
    summary = results["summary"]

    lines = [
        "# PromptBench-CV — Prompt Comparison Experiment",
        "",
        f"**Experiment ID:** `{report['experiment_id']}`  ",
        f"**Created (UTC):** `{report['created_at_utc']}`  ",
        f"**Status:** {report['experiment_status']}",
        "",
        "## 1. Objective and hypothesis",
        "",
        experiment["objective"],
        "",
        f"**Hypothesis:** {experiment['hypothesis']}",
        "",
        "## 2. Experiment configuration",
        "",
        f"- Baseline prompt: `{experiment['baseline_prompt']}`",
        f"- Candidate prompt: `{experiment['candidate_prompt']}`",
        f"- Model adapter: {configuration['model_adapter']}",
        f"- Response source: {configuration['model_response_source']}",
        f"- Evaluation engine: {configuration['evaluation_engine']}",
        f"- Validator: {configuration['validator_version']}",
        f"- Decision policy: {configuration['decision_policy_version']}",
        "",
        "### Prompt fingerprints",
        "",
        f"- B1 SHA-256: `{configuration['prompt_hashes']['B1']}`",
        f"- C1 SHA-256: `{configuration['prompt_hashes']['C1']}`",
        "",
        "## 3. Dataset",
        "",
        f"- Cases: {dataset['case_count']}",
        f"- Case IDs: {', '.join(dataset['case_ids'])}",
        f"- Dataset SHA-256: `{dataset['sha256']}`",
        "",
        "## 4. Aggregate metric comparison",
        "",
        "| Metric | B1 | C1 | Change |",
        "|---|---:|---:|---:|",
    ]

    for name, comparison in results["metric_comparisons"].items():
        baseline = comparison["baseline"]
        candidate = comparison["candidate"]
        delta = comparison["value_delta"]

        baseline_value = baseline["value"]
        candidate_value = candidate["value"]

        baseline_text = (
            "N/A"
            if baseline_value is None
            else f"{baseline_value * 100:.2f}%"
        )

        candidate_text = (
            "N/A"
            if candidate_value is None
            else f"{candidate_value * 100:.2f}%"
        )

        delta_text = (
            "N/A"
            if delta is None
            else f"{delta * 100:+.2f}%"
        )

        baseline_text += (
            f" ({baseline['numerator']}/{baseline['denominator']})"
        )
        candidate_text += (
            f" ({candidate['numerator']}/{candidate['denominator']})"
        )

        lines.append(
            f"| {name} | {baseline_text} | "
            f"{candidate_text} | {delta_text} |"
        )

    lines.extend([
        "",
        "## 5. Per-case comparison",
        "",
        "| Case | Result |",
        "|---|---|",
    ])

    for item in results["case_comparisons"]:
        status = "UNCHANGED" if item["unchanged"] else "CHANGED"
        lines.append(f"| {item['case_id']} | {status} |")

    lines.extend([
        "",
        "## 6. Summary",
        "",
        f"- Cases compared: {summary['cases_compared']}",
        f"- Unchanged cases: {summary['unchanged_cases']}",
        f"- Changed cases: {summary['changed_cases']}",
        (
            "- Aggregate results: "
            + (
                "IDENTICAL"
                if summary["aggregate_results_identical"]
                else "DIFFERENT"
            )
        ),
        "",
        "## 7. Limitations",
        "",
    ])

    for limitation in report["limitations"]:
        lines.append(f"- {limitation}")

    lines.extend([
        "",
        "## 8. Conclusion",
        "",
        report["conclusion"],
        "",
        "---",
        "",
        (
            "Generated by PromptBench-CV. Metric values and evaluation "
            "results originate from the C++ evaluation engine."
        ),
        "",
    ])

    return "\n".join(lines)


def write_experiment_report(
    result,
    case_files: list[Path],
    output_directory: Path,
) -> tuple[Path, Path]:
    """Write JSON and Markdown experiment artifacts."""

    output_directory.mkdir(parents=True, exist_ok=True)

    report = build_experiment_report(
        result=result,
        case_files=case_files,
    )

    experiment_id = report["experiment_id"]

    json_path = output_directory / f"{experiment_id}.json"
    markdown_path = output_directory / f"{experiment_id}.md"

    with json_path.open("w", encoding="utf-8") as file:
        json.dump(report, file, indent=2, ensure_ascii=False)
        file.write("\n")

    markdown_path.write_text(
        render_experiment_markdown(report),
        encoding="utf-8",
    )

    return json_path, markdown_path

