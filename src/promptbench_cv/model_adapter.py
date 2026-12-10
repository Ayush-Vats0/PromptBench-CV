from typing import Protocol


class ModelAdapter(Protocol):
    """Interface for interchangeable model adapters."""

    def generate(self, prompt: str) -> str:
        """Generate a raw response from the supplied prompt."""
        ...


class MockModelAdapter:
    """Deterministic adapter for local development and testing."""

    def __init__(self, response: str):
        if not isinstance(response, str) or not response.strip():
            raise ValueError("Mock response must be a non-empty string.")

        self._response = response

    def generate(self, prompt: str) -> str:
        if not isinstance(prompt, str) or not prompt.strip():
            raise ValueError("Prompt must be a non-empty string.")

        return self._response

