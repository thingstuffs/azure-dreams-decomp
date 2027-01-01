#include "common.h"
#include "shared/direction.h"
#include "dungeon/data.h"

/* File-coordinate identity; placement and storage owner remain unresolved. Eight per-direction x/y steps. */
const ActorDirectionStep octant_step_pairs[DIRECTION_COUNT] = {
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
    { -1, -1 },
    { 0, -1 },
    { 1, -1 },
};
