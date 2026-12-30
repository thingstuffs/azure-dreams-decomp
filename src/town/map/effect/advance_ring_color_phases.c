#include "common.h"
#include "town/map.h"

/* Advance the shaded ring's red and green sine phases by 32 and 78 and move its blue phase back by 30. */
void update_ring_color_phases(TownObjectRecord *unused, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    position->velocity_x.w.i += 0x20;
    position->velocity_y.w.i += 0x4E;
    position->velocity_z.w.i -= 0x1E;
}
