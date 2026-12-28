#include "common.h"
#include "town/map.h"

/* Adjusts three 16-bit fields in the record by fixed offsets. */
void advance_ring_color_phases(TownObjectRecord *unused, ObjectPosition *motion, SpriteFrameState *unused_sprite) {
    motion->velocity_x.w.i += 0x20;
    motion->velocity_y.w.i += 0x4E;
    motion->velocity_z.w.i -= 0x1E;
}
