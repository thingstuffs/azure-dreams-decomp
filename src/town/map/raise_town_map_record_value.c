/* Recovered retail twin. */
#include "common.h"
#include "town.h"

#include "town/map/body.h"

/* Raises field +8 by 0x200; clamps and releases the town map record once it exceeds 0x800. */
void raise_town_map_record_value(TownMapBody *body, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    WindowModel *record;
    WindowModel *first_record;
    u16 value;

    first_record = body->context;
    value = first_record->rotation_x;
    value += 0x200;
    first_record->rotation_x = value;
    record = body->context;
    if (record->rotation_x > 0x800) {
        record->rotation_x = 0x800;
        release_town_map_record(body);
    }
}
