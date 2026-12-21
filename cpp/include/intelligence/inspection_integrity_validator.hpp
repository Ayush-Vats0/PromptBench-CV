#pragma once

#include "environment/inspection_snapshot.hpp"
#include "intelligence/validation_result.hpp"

namespace promptbench::intelligence {

class InspectionIntegrityValidator {
public:
    ValidationResult validate(const environment::InspectionSnapshot& snapshot) const;
};

} // namespace promptbench::intelligence
