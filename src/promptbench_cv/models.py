from enum import Enum


class Classification(Enum):
    PRESENT = "PRESENT"
    ABSENT = "ABSENT"
    UNKNOWN = "UNKNOWN"


class TargetRole(Enum):
    PRIMARY = "PRIMARY"
    SUPPLEMENTARY = "SUPPLEMENTARY"


class AssociationStatus(Enum):
    RESOLVED = "RESOLVED"
    UNRESOLVED = "UNRESOLVED"


class VisibilityStatus(Enum):
    ADEQUATE = "ADEQUATE"
    INADEQUATE = "INADEQUATE"
    UNKNOWN = "UNKNOWN"


class InspectionStatus(Enum):
    ACCEPTED = "ACCEPTED"
    ACCEPTED_WITH_EXCEPTIONS = "ACCEPTED_WITH_EXCEPTIONS"
    REVIEW_REQUIRED = "REVIEW_REQUIRED"


class UnknownReason(Enum):
    INSUFFICIENT_VISIBILITY = "INSUFFICIENT_VISIBILITY"
    INSUFFICIENT_COVERAGE = "INSUFFICIENT_COVERAGE"
    CAPABILITY_UNVERIFIED = "CAPABILITY_UNVERIFIED"
    ASSOCIATION_UNRESOLVED = "ASSOCIATION_UNRESOLVED"
    INSUFFICIENT_EVIDENCE = "INSUFFICIENT_EVIDENCE"
    OTHER = "OTHER"


from dataclasses import dataclass


@dataclass
class TargetComponent:
    component_id: str
    role: TargetRole
    is_critical: bool
    visibility: VisibilityStatus
    coverage_status: bool | None
    detector_capability: bool | None


@dataclass
class Evidence:
    evidence_id: str
    source_reference: str
    provenance: str

@dataclass
class Detection:
    detection_id: str
    defect_type: str
    evidence_id: str
    associated_component_id: str | None
    association_status: AssociationStatus
    candidate_component_ids: list[str]

@dataclass
class Inspection:
    inspection_id: str
    targets: list[TargetComponent]
    evidence: list[Evidence]
    detections: list[Detection]


@dataclass
class AgentProposal:
    inspection_id: str
    component_id: str
    classification: Classification
    evidence_references: list[str]
    reasoning_summary: str
    unknown_reason: UnknownReason | None


@dataclass
class ComponentClassification:
    inspection_id: str
    component_id: str
    classification: Classification
    unknown_reason: UnknownReason | None
    supporting_evidence_ids: list[str]


@dataclass
class InspectionDecision:
    inspection_id: str
    status: InspectionStatus
    unresolved_association_count: int
    review_reasons: list[str]

