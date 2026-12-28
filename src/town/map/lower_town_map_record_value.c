#include "common.h"

#include "town/map/body.h"

/* Decrease the record value by 0x200, clamp at -0x800, and handle the lower limit. */
#include "town/map.h"
#include "shared/direction.h"

void decrease_town_map_x_angle_then_release(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->model;
    first_record->rotation.vx -= 0x200;
    record = body->model;
    if (record->rotation.vx < -ANGLE_HALF_TURN) {
        record->rotation.vx = -ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}
