#include "common.h"

#include "town/map/body.h"

/* Decrease the record value by 0x100, clamp at -0x400, and handle the lower limit. */
#include "town/map.h"
#include "shared/direction.h"

void decrease_town_map_y_angle_then_release(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->model;
    first_record->rotation.vy -= 0x100;
    record = body->model;
    if (record->rotation.vy < -ANGLE_QUARTER_TURN) {
        record->rotation.vy = -ANGLE_QUARTER_TURN;
        release_town_map_record(body);
    }
}
