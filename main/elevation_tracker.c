#include "elevation_tracker.h"
#include "tracker_axis.h"

/* Positive output motion raises the pointer from the horizon toward zenith.
 * The shared planner checks both the target and the pulse-rounded destination. */
static double elevation_target(const solar_data_t *solar)
{
    return solar->elevation_angle;
}

static const tracker_axis_t elevation_axis = {
    .name = "ELEVATION",
    .nvs_namespace = "el_tracker",
    .reference_hint = "enter elevation-reference <actual_deg> CONFIRM_PHYSICAL_REFERENCE",
    .max_deg = 90.0,
    .target = elevation_target,
};

bool elevation_tracker_confirm_manual_reference(double angle_deg, bool operator_confirmed)
{
    return tracker_axis_confirm_reference(&elevation_axis, angle_deg, operator_confirmed);
}

bool elevation_tracker_clear_direction(void)
{
    return tracker_axis_clear_direction(&elevation_axis);
}
