#include "common.h"

#include "town/map/body.h"

/* Increase the record value by 0x200, clamp at 0x800, and handle the upper limit. */
#include "town/map.h"
#include "shared/direction.h"

void increase_town_record_value(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->context;
    first_record->rotation_y += 0x200;
    record = body->context;
    if (record->rotation_y > ANGLE_HALF_TURN) {
        record->rotation_y = ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}

/* The value is checked through a second pointer read from body->context, written this way to match the
 * original. */
