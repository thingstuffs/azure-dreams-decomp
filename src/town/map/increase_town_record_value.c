#include "common.h"

#include "town/map/body.h"

/* Increase the record value by 0x200, clamp at 0x800, and handle the upper limit. */
#include "town/map.h"
#include "shared/direction.h"

void increase_town_map_y_angle_then_release(TownMapBody *body) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->model;
    first_record->rotation.vy += 0x200;
    record = body->model;
    if (record->rotation.vy > ANGLE_HALF_TURN) {
        record->rotation.vy = ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}

/* The value is checked through a second pointer read from body->model, written this way to match the
 * original. */
