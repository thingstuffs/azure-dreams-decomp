#ifndef TOWN_PLAYER_PROBE_OFFSET_DATA_H
#define TOWN_PLAYER_PROBE_OFFSET_DATA_H

#include "common.h"

/* Signed fixed-point offsets: correction branches test values below zero. */
extern s32 town_primary_probe_offset;
extern s32 town_secondary_probe_offset;

s32 max_adjusted_x_query_at_least_zero(s32 *position, s32 *offsets, s32 count);

#endif
