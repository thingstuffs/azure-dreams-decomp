#include "common.h"
#include "shared/direction.h"
#include "dungeon/data.h"

/* File-coordinate identity; placement and storage owner remain unresolved. Eight per-direction x/y steps. */
const ActorDirectionStep D_80921000[DIRECTION_COUNT] = {
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
    { -1, -1 },
    { 0, -1 },
    { 1, -1 },
};
