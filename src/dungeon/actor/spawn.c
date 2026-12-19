#include "common.h"
#include "dungeon/data.h"

/* File-coordinate identity; placement and storage owner remain unresolved. Eight per-direction x/y steps. */
const ActorDirectionStep D_80921000[8] = {
    {1, 0},
    {1, 1},
    {0, 1},
    {-1, 1},
    {-1, 0},
    {-1, -1},
    {0, -1},
    {1, -1},
};
