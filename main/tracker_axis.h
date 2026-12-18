#pragma once

#include <stdbool.h>
#include "solar_calc.h"

/* Internal interface to the shared single-motor scheduler. Axis definitions
 * have static lifetime because the scheduler retains the selected axis. */
typedef struct {
    const char *name;
    const char *nvs_namespace;
    const char *reference_hint;
    double max_deg;
    double (*target)(const solar_data_t *solar);
} tracker_axis_t;

bool tracker_axis_confirm_reference(const tracker_axis_t *axis, double angle_deg,
                                    bool operator_confirmed);
bool tracker_axis_clear_direction(const tracker_axis_t *axis);
