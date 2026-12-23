# Contributing

Thank you for your interest in contributing to PromptBench-CV.

Contributions such as bug reports, architectural discussions, documentation improvements, testing, and code changes are welcome.

## 1. Before Contributing

Please review the project's documentation before proposing changes, particularly:

- `README.md`
- `docs/v1.1/architecture.md`
- `docs/v1.1/project-scope.md`
- `docs/v1.1/evaluation-plan.md`
- `docs/v1.1/design-decisions.md`
- `docs/v1.1/cli-user-guide.md`

These documents describe the project's established architecture, scope, evaluation methodology, design decisions, and supported workflows.

For substantial architectural or behavioral changes, please open an issue or discussion before implementation.

## 2. Project Scope

PromptBench-CV is a C++17 and Python-based agentic inspection-classification and prompt-evaluation framework.

The V1.1 implementation includes:

- Environment-based visible corrosion evidence classification.
- A C++17 authoritative processing and evaluation core.
- Python agent orchestration.
- Python/C++ integration through pybind11.
- Structured response parsing and validation.
- Explicit decision-policy processing.
- Prompt versioning and controlled B1/C1 comparison.
- Evaluation metrics and experiment reporting.
- Custom inspection execution without evaluator ground truth.
- An interactive terminal CLI.

The project uses synthetic inspection fixtures and deterministic mock model responses.

It does not currently provide live computer-vision inference, live LLM integration, production deployment, or official inspection or safety certification.

Contributions should respect the documented V1.1 scope and existing architectural boundaries.

## 3. Code Contributions

When submitting code:

- Keep changes focused on a clearly defined issue or improvement.
- Follow the existing C++17 and Python implementation patterns.
- Preserve the separation between Python orchestration and authoritative C++ processing.
- Avoid duplicating decision-policy or evaluation logic in Python.
- Preserve established input, output, validation, and evaluation contracts.
- Maintain the distinction between inspection evidence and evaluator ground truth.
- Include appropriate tests for behavioral changes.
- Update relevant documentation when implementation behavior or interfaces change.
- Avoid unrelated refactoring in narrowly scoped contributions.

Changes to evaluation logic, classification behavior, prompt comparison, or experiment reporting should be accompanied by appropriate verification.

## 4. Testing and Verification

Before submitting a contribution, build the project and run the available verification pipeline.

The principal verification command is:

```bash
./build.sh
```

This runs the project's build and test workflow.

Contributions should not introduce regressions in existing C++ or Python tests.

Please include the verification performed when describing your changes.

Where applicable, also manually verify the affected CLI workflows.

## 5. Bug Reports

When reporting a bug, include:

- A clear description of the problem.
- Steps to reproduce it.
- Expected behavior.
- Actual behavior.
- Relevant error messages or logs.
- Operating system and build environment details when relevant.
- Relevant test results, where available.

For classification or evaluation issues, include the affected evaluation case, input data, prompt version, or experiment report where applicable.

## 6. Pull Requests

A pull request should include:

- A concise explanation of the problem being addressed.
- A description of the implementation.
- Relevant testing and verification results.
- Documentation updates, where applicable.
- Any architectural or evaluation implications.

Keep each pull request focused and make changes to established processing and evaluation contracts explicit.

## 7. Attribution and Contributions

PromptBench-CV was originally conceived, architected, designed, and developed by **Ayush Vats**.

Contributors retain copyright in their respective original contributions.

Accepted contributions may be acknowledged in the project's contributor records and Git history.

Please ensure that you have the right to submit any code, documentation, or other material you contribute under the project's MIT License.

By submitting a contribution, you agree that your contribution may be distributed under the MIT License.

## 8. License

PromptBench-CV is distributed under the [MIT License](LICENSE).

Contributions accepted into the project are intended to be distributed under the same license.

Thank you for helping improve PromptBench-CV.
