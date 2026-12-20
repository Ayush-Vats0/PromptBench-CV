#pragma once

#include "action.hpp"
#include "action_result.hpp"
#include "observation.hpp"
#include "inspection_snapshot.hpp"

namespace promptbench::environment {

class InspectionEnvironment {
public:
    virtual ~InspectionEnvironment() = default;

    virtual Observation observe() const = 0;

    virtual ActionResult execute(const ActionRequest& request) = 0;

    virtual InspectionSnapshot snapshot() const = 0;
};

} // namespace promptbench::environment

