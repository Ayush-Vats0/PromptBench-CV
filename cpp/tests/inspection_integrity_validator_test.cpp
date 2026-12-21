#include "environment/inspection_snapshot.hpp"
#include "intelligence/inspection_integrity_validator.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace promptbench::environment;
using namespace promptbench::intelligence;

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

InspectionSnapshot makeValidSnapshot()
{
    return InspectionSnapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true},

            {"LEG-02", TargetRole::SUPPLEMENTARY, false,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"},
            {"EV-002", "image-002.jpg", "Synthetic fixture"}
        },

        {
            {"DET-001", "CORROSION", "EV-001",
             AssociationStatus::RESOLVED, "LEG-01", {}},

            {"DET-002", "CORROSION", "EV-002",
             AssociationStatus::UNRESOLVED, std::nullopt, {"LEG-01", "LEG-02"}}
        }
    };
}

bool containsIssue(const ValidationResult& result, ValidationIssueCode expected)
{
    for (const auto& issue : result.issues)
    {
        if (issue.code == expected)
        {
            return true;
        }
    }

    return false;
}

void testValidInspection()
{
    InspectionIntegrityValidator validator;

    const auto result = validator.validate(makeValidSnapshot());

    require(result.status == ValidationStatus::VALID, "Valid inspection should pass.");

    require(result.issues.empty(), "Valid inspection should not contain issues.");

    std::cout << "[PASS] Valid inspection accepted\n";
}

void testEmptyAndWhitespaceOnlyIdentifiers()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"   ", std::nullopt},
        {
            {"   ", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true}
        },
        {
            {"", "image-001.jpg", "Synthetic fixture"}
        },
        {
            {"   ", "CORROSION", "",
             AssociationStatus::RESOLVED, std::nullopt, {}}
        }
    };

    const auto result = validator.validate(snapshot);

    require(result.status == ValidationStatus::INVALID, "Inspection with blank identifiers should fail.");

    require(containsIssue(result, ValidationIssueCode::EMPTY_INSPECTION_ID), "Expected empty inspection ID issue.");

    require(containsIssue(result, ValidationIssueCode::EMPTY_TARGET_COMPONENT_ID), "Expected empty target component ID issue.");

    require(containsIssue(result, ValidationIssueCode::EMPTY_EVIDENCE_ID), "Expected empty evidence ID issue.");

    require(containsIssue(result, ValidationIssueCode::EMPTY_DETECTION_ID), "Expected empty detection ID issue.");

    std::cout << "[PASS] Empty and whitespace-only identifiers rejected\n";
}

void testDuplicateIdentifiers()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true},

            {"LEG-01", TargetRole::SUPPLEMENTARY, false,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"},
            {"EV-001", "image-002.jpg", "Synthetic fixture"}
        },

        {
            {"DET-001", "CORROSION", "EV-001",
             AssociationStatus::RESOLVED, "LEG-01", {}},

            {"DET-001", "CORROSION", "EV-001",
             AssociationStatus::RESOLVED, "LEG-01", {}}
        }
    };

    const auto result = validator.validate(snapshot);

    require(result.status == ValidationStatus::INVALID, "Duplicate identifiers should fail.");

    require(containsIssue(result, ValidationIssueCode::DUPLICATE_TARGET_COMPONENT_ID), "Expected duplicate target ID issue.");

    require(containsIssue(result, ValidationIssueCode::DUPLICATE_EVIDENCE_ID), "Expected duplicate evidence ID issue.");

    require(containsIssue(result, ValidationIssueCode::DUPLICATE_DETECTION_ID), "Expected duplicate detection ID issue.");

    std::cout << "[PASS] Duplicate identifiers rejected\n";
}

void testUnknownEvidenceAndCandidateReferences()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"}
        },

        {
            {"DET-001", "CORROSION", "EV-999",
             AssociationStatus::UNRESOLVED, std::nullopt, {"LEG-99"}}
        }
    };

    const auto result = validator.validate(snapshot);

    require(result.status == ValidationStatus::INVALID, "Unknown references should fail.");

    require(containsIssue(result, ValidationIssueCode::UNKNOWN_DETECTION_EVIDENCE), "Expected unknown detection evidence issue.");

    require(containsIssue(result, ValidationIssueCode::UNKNOWN_CANDIDATE_COMPONENT), "Expected unknown candidate component issue.");

    std::cout << "[PASS] Unknown evidence and candidate references rejected\n";
}

void testAssociationStateInvariants()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"}
        },

        {
            // RESOLVED without an associated component and with candidates.
            {"DET-001", "CORROSION", "EV-001",
             AssociationStatus::RESOLVED, std::nullopt, {"LEG-01"}},

            // UNRESOLVED with a confirmed component and no candidates.
            {"DET-002", "CORROSION", "EV-001",
             AssociationStatus::UNRESOLVED, "LEG-01", {}}
        }
    };

    const auto result = validator.validate(snapshot);

    require(result.status == ValidationStatus::INVALID, "Invalid association states should fail.");

    require(containsIssue(result, ValidationIssueCode::MISSING_RESOLVED_COMPONENT), "Expected missing resolved component issue.");

    require(containsIssue(result, ValidationIssueCode::RESOLVED_DETECTION_HAS_CANDIDATES), "Expected resolved detection candidate issue.");

    require(containsIssue(result, ValidationIssueCode::UNRESOLVED_DETECTION_HAS_COMPONENT), "Expected unresolved detection component issue.");

    require(containsIssue(result, ValidationIssueCode::UNRESOLVED_DETECTION_MISSING_CANDIDATES), "Expected unresolved detection missing candidates issue.");

    std::cout << "[PASS] Association-state invariants enforced\n";
}

void testResolvedDetectionWithUnknownComponent()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"}
        },

        {
            {"DET-001", "CORROSION", "EV-001",
             AssociationStatus::RESOLVED, "LEG-99", {}}
        }
    };

    const auto result = validator.validate(snapshot);

    require(containsIssue(result, ValidationIssueCode::UNKNOWN_RESOLVED_COMPONENT), "Expected unknown resolved component issue.");

    std::cout << "[PASS] Unknown resolved component rejected\n";
}

void testInspectionMustContainTargets()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},
        {},
        {},
        {}
    };

    const auto result = validator.validate(snapshot);

    require(result.status == ValidationStatus::INVALID, "Inspection without targets should fail.");

    require(containsIssue(result, ValidationIssueCode::NO_TARGETS), "Expected no-targets issue.");

    std::cout << "[PASS] Inspection without targets rejected\n";
}

void testUnresolvedDetectionWithEmptyComponentId()
{
    InspectionIntegrityValidator validator;

    InspectionSnapshot snapshot{
        {"INSP-001", std::nullopt},

        {
            {"LEG-01", TargetRole::PRIMARY, true,
             VisibilityStatus::ADEQUATE, true, true}
        },

        {
            {"EV-001", "image-001.jpg", "Synthetic fixture"}
        },

        {
            {
                "DET-001",
                "CORROSION",
                "EV-001",
                AssociationStatus::UNRESOLVED,
                std::string{""},
                {"LEG-01"}
            }
        }
    };

    const auto result = validator.validate(snapshot);

    require(
        result.status == ValidationStatus::INVALID,
        "Unresolved detection with an explicitly empty component ID must fail."
    );

    require(
        containsIssue(
            result,
            ValidationIssueCode::UNRESOLVED_DETECTION_HAS_COMPONENT
        ),
        "Expected unresolved detection component issue."
    );

    std::cout<< "[PASS] Empty associated component ID rejected for unresolved detection\n";
}

} // namespace

int main()
{
    try
    {
        testValidInspection();
        testEmptyAndWhitespaceOnlyIdentifiers();
        testDuplicateIdentifiers();
        testUnknownEvidenceAndCandidateReferences();
        testAssociationStateInvariants();
        testResolvedDetectionWithUnknownComponent();
        testInspectionMustContainTargets();
        testUnresolvedDetectionWithEmptyComponentId();

        std::cout << "\nAll inspection integrity validator tests passed.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
