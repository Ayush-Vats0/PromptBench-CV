from pathlib import Path

from .cpp_core_adapter import CppCoreAdapter
from .evaluation_case_loader import load_evaluation_case
from .experiment_report import write_experiment_report
from .evaluation_runner import (
    ObservedExecutionStage,
    build_case_evaluation_payload,
    evaluate_case,
    execute_case,
    evaluate_prompt_comparison,
)

from .terminal_report import (
    display_case_report,
    display_evaluation_report,
    display_inspection_report,
    display_prompt_comparison_report,
    display_custom_inspection_result,
)

from .custom_inspection import (
    parse_custom_inspection_json,
    run_custom_inspection,
)
from .model_adapter import MockModelAdapter

PROJECT_ROOT = Path(__file__).resolve().parents[2]
EVALUATION_CASES_DIR = PROJECT_ROOT / "data" / "evaluation" / "cases"


def get_case_files() -> list[Path]:
    return sorted(EVALUATION_CASES_DIR.glob("TC-*.json"))

def read_multiline_input(label: str) -> str:
    """Read pasted multiline text until the END marker."""

    print(f"\n{label}")
    print("Paste or type the content below.")
    print("Enter END on a separate line when finished.")
    print("-" * 64)

    lines = []

    while True:
        try:
            line = input()
        except EOFError as exc:
            raise ValueError(
                "Input ended before the END marker."
            ) from exc

        if line.strip() == "END":
            break

        lines.append(line)

    content = "\n".join(lines)

    if not content.strip():
        raise ValueError("Input cannot be empty.")

    return content


def select_evaluation_case():
    """Load and return one case selected by the user."""

    case_files = get_case_files()

    if not case_files:
        print("\nNo evaluation cases found.")
        return None

    print("\nAVAILABLE EVALUATION CASES")
    print("-" * 48)

    for path in case_files:
        print(f"- {path.stem}")

    selected_id = input(
        "\nEnter case ID (e.g. TC-001): "
    ).strip().upper()

    selected_file = next(
        (
            path for path in case_files
            if path.stem == selected_id
        ),
        None,
    )

    if selected_file is None:
        print(f"\nUnknown evaluation case: {selected_id}")
        return None

    return load_evaluation_case(selected_file)


def run_evaluation_suite() -> None:
    """Execute all evaluation fixtures and display aggregate results."""

    case_files = get_case_files()

    if not case_files:
        print("\nNo evaluation cases found.")
        print(f"Expected directory: {EVALUATION_CASES_DIR}")
        return

    print("\nLoading evaluation cases...")

    cases = [load_evaluation_case(path) for path in case_files]

    print(f"Loaded {len(cases)} evaluation cases.")

    core_adapter = CppCoreAdapter()
    evaluation_payloads = []

    total_targets = 0
    total_model_invocations = 0
    total_pre_model_rejections = 0
    total_execution_mismatches = 0

    print("\nExecuting agent pipeline...")

    for index, case in enumerate(cases, start=1):
        print(f"[{index}/{len(cases)}] Executing {case.case_id}...")

        execution_result = execute_case(
            case=case,
            core_adapter=core_adapter,
        )

        total_targets += len(execution_result.target_results)

        total_execution_mismatches += len(
            execution_result.execution_mismatches
        )

        for target_result in execution_result.target_results:
            total_model_invocations += (
                target_result.model_invocation_count
            )

            if (
                target_result.observed_stage
                == ObservedExecutionStage.REJECTED_BEFORE_MODEL
            ):
                total_pre_model_rejections += 1

        evaluation_payloads.append(
            build_case_evaluation_payload(
                case=case,
                execution_result=execution_result,
                core_adapter=core_adapter,
            )
        )

    if total_execution_mismatches:
        raise RuntimeError(
            "Evaluation stopped because execution mismatches were detected."
        )

    print("\nRunning C++ evaluation engine...")

    batch_result = core_adapter.evaluate_batch(
        {"cases": evaluation_payloads}
    )

    aggregate_result = batch_result.get("aggregate_result")

    if aggregate_result is None:
        raise RuntimeError(
            "C++ evaluation façade did not return aggregate results."
        )

    display_evaluation_report(
        aggregate_result=aggregate_result,
        case_count=len(cases),
        target_count=total_targets,
        model_invocations=total_model_invocations,
        pre_model_rejections=total_pre_model_rejections,
        execution_mismatches=total_execution_mismatches,
    )


def run_prompt_comparison() -> None:
    """Execute, compare, and persist the B1 versus C1 experiment."""

    case_files = get_case_files()

    if not case_files:
        print("\nNo evaluation cases found.")
        return

    print("\nLoading evaluation cases...")

    cases = [
        load_evaluation_case(path)
        for path in case_files
    ]

    print(f"Loaded {len(cases)} evaluation cases.")

    core_adapter = CppCoreAdapter()

    print("\nExecuting baseline and candidate prompts...")
    print("Baseline: B1")
    print("Candidate: C1")

    result = evaluate_prompt_comparison(
        cases=cases,
        core_adapter=core_adapter,
    )

    display_prompt_comparison_report(result)

    output_directory = (
        PROJECT_ROOT / "reports" / "experiments"
    )

    json_path, markdown_path = write_experiment_report(
        result=result,
        case_files=case_files,
        output_directory=output_directory,
    )

    print("\nEXPERIMENT ARTIFACTS")
    print("-" * 72)
    print(f"JSON     : {json_path}")
    print(f"Markdown : {markdown_path}")

def run_custom_inspection_mode() -> None:
    """Accept custom inspection JSON and process one selected target."""

    raw_inspection = read_multiline_input(
        "CUSTOM INSPECTION JSON"
    )

    custom_input = parse_custom_inspection_json(raw_inspection)

    inspection = custom_input.inspection

    print("\nINSPECTION LOADED SUCCESSFULLY")
    print("-" * 48)
    print(f"Inspection ID: {inspection.inspection_id}")

    print("\nAVAILABLE TARGET COMPONENTS")

    for target in inspection.targets:
        print(f"- {target.component_id}")

    component_id = input(
        "\nEnter target component ID: "
    ).strip()

    if component_id not in custom_input.target_evidence:
        raise ValueError(
            f"Unknown target component: {component_id}"
        )

    raw_response = read_multiline_input(
        "MOCK MODEL PROPOSAL JSON"
    )

    adapter = MockModelAdapter(raw_response)
    core_adapter = CppCoreAdapter()

    print("\nRunning custom inspection through agent pipeline...")

    result = run_custom_inspection(
        custom_input=custom_input,
        component_id=component_id,
        adapter=adapter,
        core_adapter=core_adapter,
    )

    display_custom_inspection_result(result)

def run_case_explorer() -> None:
    """Execute and display one selected evaluation case."""

    case = select_evaluation_case()

    if case is None:
        return

    core_adapter = CppCoreAdapter()

    print(f"\nExecuting {case.case_id}...")

    result = evaluate_case(
        case=case,
        core_adapter=core_adapter,
    )

    display_case_report(case, result)


def run_inspection_analysis() -> None:
    """Display the agent-visible inspection information."""

    case = select_evaluation_case()

    if case is None:
        return

    display_inspection_report(case)


def main() -> None:
    """Display the PromptBench-CV terminal menu."""

    while True:
        print()
        print("=" * 48)
        print("PROMPTBENCH-CV")
        print("Agentic Inspection & Prompt Evaluation")
        print("=" * 48)
        print("1. Run evaluation suite")
        print("2. Explore individual evaluation case")
        print("3. Inspect inspection details")
        print("4. Compare baseline B1 vs candidate C1")
        print("5. Run custom inspection")
        print("0. Exit")
        print("=" * 48)

        choice = input("Select option: ").strip()

        if choice == "1":
            try:
                run_evaluation_suite()
            except Exception as exc:
                print("\nERROR: Evaluation could not be completed.")
                print(f"{type(exc).__name__}: {exc}")

            input("\nPress Enter to return to the menu...")

        elif choice == "2":
            try:
                run_case_explorer()
            except Exception as exc:
                print("\nERROR: Case exploration could not be completed.")
                print(f"{type(exc).__name__}: {exc}")

            input("\nPress Enter to return to the menu...")

        elif choice == "3":
            try:
                run_inspection_analysis()
            except Exception as exc:
                print("\nERROR: Inspection analysis could not be completed.")
                print(f"{type(exc).__name__}: {exc}")

            input("\nPress Enter to return to the menu...")

        elif choice == "4":
            try:
                run_prompt_comparison()
            except Exception as exc:
                print("\nERROR: Prompt comparison could not be completed.")
                print(f"{type(exc).__name__}: {exc}")

            input("\nPress Enter to return to the menu...")

        elif choice == "5":
            try:
                run_custom_inspection_mode()
            except Exception as exc:
                print("\nERROR: Custom inspection could not be completed.")
                print(f"{type(exc).__name__}: {exc}")

            input("\nPress Enter to return to the menu...")

        elif choice == "0":
            print("\nExiting PromptBench-CV.")
            break

        else:
            print("\nInvalid option. Please select 1, 2, 3, 4, 5 or 0.")


if __name__ == "__main__":
    main()
