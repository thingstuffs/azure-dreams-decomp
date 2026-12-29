#include "common.h"

#include "town/map/body.h"

/* Decreases the town map model's Y rotation by 0x100. If it goes below -0x400, clamps it there and releases the map
 * record. */
#include "town/map.h"
#include "shared/direction.h"

void decrease_town_map_y_angle_then_release(TownMapBody *body) {
    WindowModel *model;
    WindowModel *rotated_model;

    rotated_model = body->draw.render.model;
    rotated_model->rotation.vy -= 0x100;
    model = body->draw.render.model;
    if (model->rotation.vy < -ANGLE_QUARTER_TURN) {
        model->rotation.vy = -ANGLE_QUARTER_TURN;
        release_town_map_record(body);
    }
}
