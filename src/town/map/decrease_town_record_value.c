#include "common.h"

#include "town/map/body.h"

/* Decrease the record value by 0x100, clamp at -0x400, and handle the lower limit. */
#include "town/map.h"
#include "shared/direction.h"

void decrease_town_record_value(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->context;
    first_record->rotation_y -= 0x100;
    record = body->context;
    if (record->rotation_y < -ANGLE_QUARTER_TURN) {
        record->rotation_y = -ANGLE_QUARTER_TURN;
        release_town_map_record(body);
    }
}
