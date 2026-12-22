from promptbench_cv.prompt_templates import (
    PromptVersion,
    BASELINE_INSTRUCTIONS,
    CANDIDATE_INSTRUCTIONS,
    get_prompt_instructions,
)


def test_b1_returns_baseline_instructions():
    assert (
        get_prompt_instructions(PromptVersion.B1)
        == BASELINE_INSTRUCTIONS
    )


def test_c1_returns_candidate_instructions():
    assert (
        get_prompt_instructions(PromptVersion.C1)
        == CANDIDATE_INSTRUCTIONS
    )


def test_b1_and_c1_are_different():
    assert BASELINE_INSTRUCTIONS != CANDIDATE_INSTRUCTIONS


def test_invalid_prompt_version_is_rejected():
    try:
        get_prompt_instructions("B1")
    except ValueError:
        pass
    else:
        raise AssertionError(
            "An invalid prompt version should be rejected."
        )


def test_c1_requires_exact_json_output():
    assert "exactly one valid JSON object" in CANDIDATE_INSTRUCTIONS
    assert "Do not include additional fields." in CANDIDATE_INSTRUCTIONS


def test_c1_defines_allowed_unknown_reasons():
    expected_reasons = [
        "INSUFFICIENT_VISIBILITY",
        "INSUFFICIENT_COVERAGE",
        "CAPABILITY_UNVERIFIED",
        "ASSOCIATION_UNRESOLVED",
        "INSUFFICIENT_EVIDENCE",
        "OTHER",
    ]

    for reason in expected_reasons:
        assert reason in CANDIDATE_INSTRUCTIONS

