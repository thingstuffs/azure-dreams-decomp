#include "common.h"

#include "town/map/body.h"

/* Decrease the record value by 0x100, clamp at -0x400, and handle the lower limit. */
#include "town/map.h"

void decrease_town_record_value(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;
    u16 value;

    first_record = body->context;
    value = first_record->rotation_y;
    value -= 0x100;
    first_record->rotation_y = value;
    record = body->context;
    if (record->rotation_y < -0x400) {
        record->rotation_y = -0x400;
        release_town_map_record(body);
    }
}
