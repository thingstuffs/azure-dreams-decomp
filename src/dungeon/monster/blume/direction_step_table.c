#include "dungeon/monster/blume.h"

/* Velocity steps indexed by the actor's facing; the diagonals are two units long on each axis. */
const SignedPair16 blume_slot_g_direction_steps[8] __attribute__((aligned(4))) = {
    { 1, 0 },
    { 2, 2 },
    { 0, 1 },
    { -2, 2 },
    { -1, 0 },
    { -2, -2 },
    { 0, -1 },
    { 2, -2 }
};
