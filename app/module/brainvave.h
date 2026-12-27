/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "app.h"
/* Host-facing functions exposed by port.c. The host owns audio mixing, hardware and persistence. */
void tw_background(void);
int tw_bus_active(void);
void tw_force_home(void);
void tw_sync_input(void);
void tw_draw_only(void);
void tw_pitch_levels(uint8_t level[12]);
int tw_pitch_keys_allowed(void);
/* Active references in hundredths of Hz; pull amount 0..100. No active playback => zero references. */
void tw_pull_reference(int *beat, int *center, int *amount);
