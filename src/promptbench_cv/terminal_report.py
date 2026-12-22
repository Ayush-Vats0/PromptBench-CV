def _format_metric(metric: dict) -> str:
    """Format a metric with its numerator and denominator."""

    value = metric.get("value")
    numerator = metric.get("numerator", 0)
    denominator = metric.get("denominator", 0)

    if value is None:
        return f"N/A ({numerator}/{denominator})"

    return f"{value * 100:.2f}% ({numerator}/{denominator})"


def display_evaluation_report(
    aggregate_result: dict,
    case_count: int,
    target_count: int,
    model_invocations: int,
    pre_model_rejections: int,
    execution_mismatches: int,
) -> None:
    """Display the aggregate evaluation results in the terminal."""

    confusion = aggregate_result["confusion_matrix"]

    print()
    print("=" * 64)
    print("PROMPTBENCH-CV — EVALUATION REPORT")
    print("Synthetic fixtures | Deterministic mock model responses")
    print("=" * 64)

    print("\nEXECUTION SUMMARY")
    print("-" * 64)
    print(f"Evaluation cases       : {case_count}")
    print(f"Targets evaluated      : {target_count}")
    print(f"Model invocations      : {model_invocations}")
    print(f"Rejected before model  : {pre_model_rejections}")
    print(f"Execution mismatches   : {execution_mismatches}")

    print("\nCLASSIFICATION SUMMARY")
    print("-" * 64)
    print(
        "Binary cases evaluated : "
        f"{aggregate_result['binary_classification_cases_evaluated']}"
    )
    print(
        "Non-definitive excluded: "
        f"{aggregate_result['non_definitive_cases_excluded']}"
    )
    print(f"UNKNOWN results         : {aggregate_result['unknown_count']}")

    print("\nCONFUSION MATRIX")
    print("-" * 64)
    print(f"True positives  : {confusion['true_positives']}")
    print(f"False positives : {confusion['false_positives']}")
    print(f"True negatives  : {confusion['true_negatives']}")
    print(f"False negatives : {confusion['false_negatives']}")

    print("\nCLASSIFICATION METRICS")
    print("-" * 64)

    for name in (
        "precision",
        "recall",
        "f1",
        "false_positive_rate",
        "unknown_rate",
    ):
        print(f"{name.replace('_', ' ').title():25}: "
              f"{_format_metric(aggregate_result[name])}")

    print("\nOUTPUT RELIABILITY")
    print("-" * 64)

    for name in (
        "schema_compliance",
        "semantic_compliance",
        "target_association_accuracy",
        "scope_violation_rate",
    ):
        print(f"{name.replace('_', ' ').title():25}: "
              f"{_format_metric(aggregate_result[name])}")

    print("\nASSOCIATION AND INSPECTION")
    print("-" * 64)

    for name in (
        "unresolved_association_rate",
        "inspection_status_accuracy",
    ):
        print(f"{name.replace('_', ' ').title():25}: "
              f"{_format_metric(aggregate_result[name])}")

    print("\nUNKNOWN REASON BREAKDOWN")
    print("-" * 64)

    reasons = aggregate_result.get("unknown_reason_counts", {})

    if reasons:
        for reason, count in sorted(reasons.items()):
            print(f"{reason:30}: {count}")
    else:
        print("No UNKNOWN results.")

    print("\n" + "=" * 64)
    print("Evaluation completed.")
    print("Note: These results measure the synthetic V1 test baseline,")
    print("not the performance of a real computer-vision model.")
    print("=" * 64)


def display_case_report(case, result: dict) -> None:
    """Display execution and evaluation details for one case."""

    execution = result["execution_result"]
    evaluation = result["evaluation_result"]

    print()
    print("=" * 64)
    print(f"CASE EXPLORER — {case.case_id}")
    print("=" * 64)

    print(f"\nDescription: {case.description}")
    print(
        "Inspection ID: "
        f"{case.agent_input.inspection.inspection_id}"
    )

    print("\nTARGET EXECUTION RESULTS")
    print("-" * 64)

    for target in execution.target_results:
        print(f"\nComponent: {target.component_id}")
        print(f"Execution stage : {target.observed_stage.value}")
        print(f"Execution status: {target.execution_status.value}")
        print(f"Model calls     : {target.model_invocation_count}")

        if target.core_result is not None:
            classification = target.core_result.get(
                "component_classification", {}
            )

            print(
                "Classification  : "
                f"{classification.get('classification', 'N/A')}"
            )
            print(
                "UNKNOWN reason  : "
                f"{classification.get('unknown_reason') or 'N/A'}"
            )
            evidence_ids = classification.get(
                "supporting_evidence_ids", []
            )

        elif target.observed_stage.value == "REJECTED_BEFORE_MODEL":
            print("Classification  : UNKNOWN")
            print("UNKNOWN reason  : ASSOCIATION_UNRESOLVED")

            evidence_ids = sorted({
                detection.evidence_id
                for detection in case.agent_input.inspection.detections
                if (
                    detection.association_status.value == "UNRESOLVED"
                    and target.component_id
                    in detection.candidate_component_ids
                )
            })

        else:
            print("Classification  : Not available")
            evidence_ids = []

        print(
            "Supporting evidence: "
            + (", ".join(evidence_ids) if evidence_ids else "None")
        )

        if target.error_message:
            print(f"Execution error : {target.error_message}")

    print("\nEXECUTION MISMATCHES")
    print("-" * 64)

    if execution.execution_mismatches:
        for mismatch in execution.execution_mismatches:
            print(f"- {mismatch}")
    else:
        print("None")

    print("\nPER-CASE EVALUATION")
    print("-" * 64)

    confusion = evaluation["confusion_matrix"]

    print(
        "Components evaluated : "
        f"{evaluation['component_results_evaluated']}"
    )
    print(
        "Binary cases         : "
        f"{evaluation['binary_classification_cases_evaluated']}"
    )
    print(f"UNKNOWN results      : {evaluation['unknown_count']}")

    print("\nConfusion matrix:")
    print(f"  TP: {confusion['true_positives']}")
    print(f"  FP: {confusion['false_positives']}")
    print(f"  TN: {confusion['true_negatives']}")
    print(f"  FN: {confusion['false_negatives']}")

    print("\nMetrics:")
    for name in (
        "precision",
        "recall",
        "f1",
        "false_positive_rate",
        "unknown_rate",
        "schema_compliance",
        "semantic_compliance",
        "target_association_accuracy",
        "unresolved_association_rate",
        "inspection_status_accuracy",
    ):
        print(
            f"  {name.replace('_', ' ').title():30}: "
            f"{_format_metric(evaluation[name])}"
        )

    print("\n" + "=" * 64)


def display_inspection_report(case) -> None:
    """Display the inspection information available to the agent."""

    inspection = case.agent_input.inspection

    print()
    print("=" * 68)
    print("PROMPTBENCH-CV — INSPECTION ANALYSIS")
    print("Agent-visible inspection information")
    print("=" * 68)

    print(f"\nCase ID       : {case.case_id}")
    print(f"Description   : {case.description}")
    print(f"Inspection ID : {inspection.inspection_id}")

    # Target components
    print("\n1. TARGET COMPONENTS")
    print("-" * 68)

    for target in inspection.targets:
        print(f"\nComponent ID       : {target.component_id}")
        print(f"Role               : {target.role.value}")
        print(f"Critical           : {target.is_critical}")
        print(f"Visibility         : {target.visibility.value}")

        coverage = (
            "UNKNOWN"
            if target.coverage_status is None
            else str(target.coverage_status)
        )

        capability = (
            "UNKNOWN"
            if target.detector_capability is None
            else str(target.detector_capability)
        )

        print(f"Coverage verified  : {coverage}")
        print(f"Detector capability: {capability}")

    # Evidence records
    print("\n\n2. AVAILABLE EVIDENCE")
    print("-" * 68)

    if not inspection.evidence:
        print("No evidence records available.")

    for evidence in inspection.evidence:
        print(f"\nEvidence ID     : {evidence.evidence_id}")
        print(f"Source reference: {evidence.source_reference}")
        print(f"Provenance      : {evidence.provenance}")

    # Evidence assigned to individual targets
    print("\n\n3. TARGET-EVIDENCE ASSIGNMENTS")
    print("-" * 68)

    if not case.agent_input.target_evidence:
        print("No target-evidence assignments available.")

    for assignment in case.agent_input.target_evidence:
        evidence_ids = (
            ", ".join(assignment.evidence_ids)
            if assignment.evidence_ids
            else "None"
        )

        print(f"\nComponent       : {assignment.component_id}")
        print(f"Evidence IDs    : {evidence_ids}")

    # Detection records
    print("\n\n4. DETECTION RECORDS")
    print("-" * 68)

    if not inspection.detections:
        print("No detection records available.")

    for detection in inspection.detections:
        print(f"\nDetection ID    : {detection.detection_id}")
        print(f"Defect type     : {detection.defect_type}")
        print(f"Evidence ID     : {detection.evidence_id}")
        print(
            "Association     : "
            f"{detection.association_status.value}"
        )

        if detection.association_status.value == "RESOLVED":
            print(
                "Associated target: "
                f"{detection.associated_component_id}"
            )
        else:
            candidates = (
                ", ".join(detection.candidate_component_ids)
                if detection.candidate_component_ids
                else "None"
            )
            print(f"Candidate targets : {candidates}")
            print("Association result: UNRESOLVED")

    print("\n" + "=" * 68)
    print("End of inspection analysis.")
    print("Only agent-visible inspection information is displayed.")
    print("=" * 68)

def display_prompt_comparison_report(result) -> None:
    """Display the paired B1 versus C1 evaluation report."""

    baseline = result.baseline_aggregate
    candidate = result.candidate_aggregate

    print()
    print("=" * 72)
    print("PROMPTBENCH-CV — BASELINE VS CANDIDATE")
    print("B1 versus C1 | Deterministic mock responses")
    print("=" * 72)

    print("\nAGGREGATE COMPARISON")
    print("-" * 72)

    print(
        f"{'METRIC':32}"
        f"{'B1':18}"
        f"{'C1':18}"
        f"{'CHANGE':12}"
    )

    print("-" * 72)

    for name, comparison in result.metric_comparisons.items():
        baseline_metric = comparison["baseline"]
        candidate_metric = comparison["candidate"]

        baseline_value = baseline_metric["value"]
        candidate_value = candidate_metric["value"]

        if baseline_value is None:
            baseline_text = "N/A"
        else:
            baseline_text = f"{baseline_value * 100:.2f}%"

        if candidate_value is None:
            candidate_text = "N/A"
        else:
            candidate_text = f"{candidate_value * 100:.2f}%"

        delta = comparison["value_delta"]

        if delta is None:
            change_text = "N/A"
        elif delta > 0:
            change_text = f"+{delta * 100:.2f}%"
        elif delta < 0:
            change_text = f"{delta * 100:.2f}%"
        else:
            change_text = "0.00%"

        print(
            f"{name:32}"
            f"{baseline_text:18}"
            f"{candidate_text:18}"
            f"{change_text:12}"
        )

        print(
            f"{'':32}"
            f"B1: {baseline_metric['numerator']}/"
            f"{baseline_metric['denominator']}"
            f"{'':4}"
            f"C1: {candidate_metric['numerator']}/"
            f"{candidate_metric['denominator']}"
        )

    print("\nPER-CASE COMPARISON")
    print("-" * 72)

    unchanged_count = 0
    changed_count = 0

    for comparison in result.case_comparisons:
        if comparison["unchanged"]:
            unchanged_count += 1
            status = "UNCHANGED"
        else:
            changed_count += 1
            status = "CHANGED"

        print(f"{comparison['case_id']:12}: {status}")

    print("\nCOMPARISON SUMMARY")
    print("-" * 72)
    print(f"Cases compared : {len(result.case_comparisons)}")
    print(f"Unchanged      : {unchanged_count}")
    print(f"Changed        : {changed_count}")

    aggregate_identical = baseline == candidate

    print(
        "Aggregate results: "
        + ("IDENTICAL" if aggregate_identical else "DIFFERENT")
    )

    print("\nEXPERIMENTAL LIMITATION")
    print("-" * 72)
    print(
        "The deterministic mock adapter returns fixed responses "
        "independently of prompt text."
    )
    print(
        "Consequently, this experiment tests comparison "
        "infrastructure and reproducibility, not actual prompt "
        "quality or model behaviour improvement."
    )

    print("=" * 72)


def display_custom_inspection_result(result) -> None:
    """Display a custom agent proposal and its C++ processing result."""

    proposal = result.proposal
    core_result = result.core_result

    print()
    print("=" * 64)
    print("PROMPTBENCH-CV — CUSTOM INSPECTION RESULT")
    print("=" * 64)

    print("\nAGENT PROPOSAL")
    print("-" * 64)
    print(f"Inspection ID      : {proposal.inspection_id}")
    print(f"Component ID       : {proposal.component_id}")
    print(f"Classification     : {proposal.classification.value}")
    print(
        "Evidence references: "
        + (
            ", ".join(proposal.evidence_references)
            if proposal.evidence_references
            else "None"
        )
    )
    print(f"Reasoning          : {proposal.reasoning_summary}")
    print(
        "UNKNOWN reason     : "
        + (
            proposal.unknown_reason.value
            if proposal.unknown_reason is not None
            else "N/A"
        )
    )

    validation = core_result.get("validation", {})

    print("\nC++ PROCESSING RESULT")
    print("-" * 64)
    print(f"Validation status: {validation.get('status', 'UNKNOWN')}")

    issues = validation.get("issues", [])

    if issues:
        print("\nValidation issues:")
        for issue in issues:
            print(
                f"- {issue.get('code', 'UNKNOWN')}: "
                f"{issue.get('message', '')}"
            )

    classification = core_result.get("component_classification")

    if classification is not None:
        print("\nC++ COMPONENT CLASSIFICATION")
        print("-" * 64)
        print(
            f"Classification: {classification['classification']}"
        )
        print(
            "UNKNOWN reason: "
            f"{classification.get('unknown_reason') or 'N/A'}"
        )

        evidence_ids = classification.get(
            "supporting_evidence_ids", []
        )

        print(
            "Supporting evidence: "
            + (", ".join(evidence_ids) if evidence_ids else "None")
        )

    print("\n" + "=" * 64)
    print("Custom inspection processing completed.")
    print("=" * 64)

