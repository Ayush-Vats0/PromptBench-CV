from promptbench_cv.models import (
    Classification,
    TargetRole,
    VisibilityStatus,
    TargetComponent,
)

target = TargetComponent(
    component_id="LEG-01",
    role=TargetRole.PRIMARY,
    is_critical=True,
    visibility=VisibilityStatus.ADEQUATE,
    coverage_status=True,
    detector_capability=True,
)

print(target)
print(Classification.PRESENT.value)
