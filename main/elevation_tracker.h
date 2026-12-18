#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Degrees above horizontal. A calibrated reference starts physical tracking. */
bool elevation_tracker_confirm_manual_reference(double angle_deg, bool operator_confirmed);
bool elevation_tracker_clear_direction(void);

#ifdef __cplusplus
}
#endif
