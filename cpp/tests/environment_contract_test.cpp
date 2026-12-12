#include "environment/action.hpp"
#include "environment/action_result.hpp"
#include "environment/inspection_environment.hpp"
#include "environment/observation.hpp"

#include <type_traits>

using namespace promptbench::environment;

static_assert(
    std::is_abstract<InspectionEnvironment>::value,
    "InspectionEnvironment must remain abstract."
);

static_assert(
    !std::is_copy_constructible<InspectionEnvironment>::value,
    "InspectionEnvironment must not be copied."
);

static_assert(
    std::is_default_constructible<ActionRequest>::value,
    "ActionRequest must be default constructible."
);

static_assert(
    std::is_default_constructible<Observation>::value,
    "Observation must be default constructible."
);

static_assert(
    std::is_default_constructible<ActionResult>::value,
    "ActionResult must be default constructible."
);

int main()
{
    return 0;
}
