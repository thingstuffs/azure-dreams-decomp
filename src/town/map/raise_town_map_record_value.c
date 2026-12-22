#include "common.h"
#include "town.h"

#include "town/map/body.h"

/* Raises field +8 by 0x200; clamps and releases the town map record once it exceeds 0x800. */
void raise_town_map_record_value(TownMapBody *body, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->context;
    first_record->rotation_x += 0x200;
    record = body->context;
    if (record->rotation_x > 0x800) {
        record->rotation_x = 0x800;
        release_town_map_record(body);
    }
}
