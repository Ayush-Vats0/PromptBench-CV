from promptbench_cv.model_adapter import MockModelAdapter


mock_response = """
{
    "classification": "PRESENT",
    "evidence_references": ["EV-001"],
    "reasoning_summary": "Visible corrosion is supported by the supplied evidence.",
    "unknown_reason": null
}
"""

adapter = MockModelAdapter(mock_response)

prompt = "Classify corrosion evidence for LEG-01."

response = adapter.generate(prompt)

assert response == mock_response

print("Mock adapter response: PASSED")

# Verify that the adapter rejects an empty prompt.
try:
    adapter.generate("")
except ValueError:
    print("Empty prompt rejection: PASSED")
else:
    raise AssertionError("Empty prompt was not rejected.")

