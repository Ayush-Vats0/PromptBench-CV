import json

import _promptbench_core

from .models import Inspection, AgentProposal


class CppCoreAdapter:
    """Adapter between Python domain objects and the C++ processing core."""

    @staticmethod
    def serialize_inspection(inspection: Inspection) -> str:
        if not isinstance(inspection, Inspection):
            raise TypeError("Expected an Inspection instance.")

        data = {
            "inspection": {
                "inspection_id": inspection.inspection_id
            },
            "targets": [
                {
                    "component_id": target.component_id,
                    "role": target.role.value,
                    "is_critical": target.is_critical,
                    "visibility": target.visibility.value,
                    "coverage_status": target.coverage_status,
                    "detector_capability": target.detector_capability,
                }
                for target in inspection.targets
            ],
            "evidence": [
                {
                    "evidence_id": evidence.evidence_id,
                    "source_reference": evidence.source_reference,
                    "provenance": evidence.provenance,
                }
                for evidence in inspection.evidence
            ],
            "detections": [
                {
                    "detection_id": detection.detection_id,
                    "defect_type": detection.defect_type,
                    "evidence_id": detection.evidence_id,
                    "association_status": detection.association_status.value,
                    "associated_component_id":
                        detection.associated_component_id,
                    "candidate_component_ids":
                        detection.candidate_component_ids,
                }
                for detection in inspection.detections
            ],
        }

        return json.dumps(data)

    @staticmethod
    def serialize_proposal(proposal: AgentProposal) -> str:
        if not isinstance(proposal, AgentProposal):
            raise TypeError("Expected an AgentProposal instance.")

        data = {
            "inspection_id": proposal.inspection_id,
            "component_id": proposal.component_id,
            "classification": proposal.classification.value,
            "evidence_references": proposal.evidence_references,
            "reasoning_summary": proposal.reasoning_summary,
            "unknown_reason": (
                proposal.unknown_reason.value
                if proposal.unknown_reason is not None
                else None
            ),
        }

        return json.dumps(data)

    def evaluate_component(
        self,
        inspection: Inspection,
        proposal: AgentProposal,
    ) -> dict:
        inspection_json = self.serialize_inspection(inspection)
        proposal_json = self.serialize_proposal(proposal)

        response_json = _promptbench_core.evaluate_component(
            inspection_json,
            proposal_json,
        )

        return json.loads(response_json)

    def evaluate_inspection(self, inspection: Inspection) -> dict:
        inspection_json = self.serialize_inspection(inspection)

        response_json = _promptbench_core.evaluate_inspection(
            inspection_json
        )

        return json.loads(response_json)

    def validate_inspection(self, inspection: Inspection) -> dict:
        inspection_json = self.serialize_inspection(inspection)

        response_json = _promptbench_core.validate_inspection(
            inspection_json
        )

        return json.loads(response_json)

    def evaluate_batch(self, evaluation_batch: dict) -> dict:
        if not isinstance(evaluation_batch, dict):
            raise TypeError("Expected an evaluation batch dictionary.")

        evaluation_json = json.dumps(evaluation_batch)

        response_json = _promptbench_core.evaluate_batch(
            evaluation_json
        )

        return json.loads(response_json)
