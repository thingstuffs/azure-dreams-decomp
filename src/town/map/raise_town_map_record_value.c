#include "common.h"
#include "town.h"

#include "town/map/body.h"
#include "shared/direction.h"

/* Turns the map record about x by 0x200; clamps and releases the town map record once it exceeds 0x800. */
void increase_town_map_x_angle_then_release(TownMapBody *body, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    WindowModel *record;
    WindowModel *first_record;

    first_record = body->model;
    first_record->rotation.vx += 0x200;
    record = body->model;
    if (record->rotation.vx > ANGLE_HALF_TURN) {
        record->rotation.vx = ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}
