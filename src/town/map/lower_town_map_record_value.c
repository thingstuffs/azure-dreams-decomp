#include "common.h"

#include "town/map/body.h"

/* Decrease the record value by 0x200, clamp at -0x800, and handle the lower limit. */
#include "town/map.h"
#include "shared/direction.h"

void lower_town_map_record_value(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->context;
    first_record->rotation_x -= 0x200;
    record = body->context;
    if (record->rotation_x < -ANGLE_HALF_TURN) {
        record->rotation_x = -ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}
