#ifndef TOWN_PLAYER_PROBE_OFFSET_DATA_H
#define TOWN_PLAYER_PROBE_OFFSET_DATA_H

#include "common.h"

/* Signed fixed-point offsets: correction branches test values below zero. */
extern s32 town_primary_probe_offset;
extern s32 town_secondary_probe_offset;

s32 find_greatest_surface_x_over_probes(s32 *position, s32 *offsets, s32 count);

#endif
