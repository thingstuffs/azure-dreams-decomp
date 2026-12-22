#include "common.h"

#include "town/map/body.h"

/* Increase the record value by 0x200, clamp at 0x800, and handle the upper limit. */
#include "town/map.h"

void increase_town_record_value(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;
    u16 value;

    first_record = body->context;
    value = first_record->rotation_y;
    value += 0x200;
    first_record->rotation_y = value;
    record = body->context;
    if (record->rotation_y >= 0x801) {
        record->rotation_y = 0x800;
        release_town_map_record(body);
    }
}

/* The value is checked through a second pointer read from body->context, written this way to match the
 * original. */
