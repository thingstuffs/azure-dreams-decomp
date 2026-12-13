#include "common.h"
#include "town/map.h"

/* Adjusts three 16-bit fields in the record by fixed offsets. */
void adjust_record_fields(TownObjectRecord *unused, ObjectPosition *record, SpriteFrameState *unused_sprite) {
    record->velocity_x.w.i += 0x20;
    record->velocity_y.w.i += 0x4E;
    record->velocity_z.w.i -= 0x1E;
}
