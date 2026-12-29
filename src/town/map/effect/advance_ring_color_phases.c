#include "common.h"
#include "town/map.h"

/* Advance the shaded ring's red and green sine phases by 32 and 78 and move its blue phase back by 30. */
void advance_ring_color_phases(TownObjectRecord *unused, ObjectPosition *motion, SpriteFrameState *unused_sprite) {
    motion->velocity_x.w.i += 0x20;
    motion->velocity_y.w.i += 0x4E;
    motion->velocity_z.w.i -= 0x1E;
}
