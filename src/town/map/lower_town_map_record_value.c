#include "common.h"

#include "town/map/body.h"

/* Decreases the town map model's X rotation by 0x200. If it goes below -0x800, clamps it there and releases the map
 * record. */
#include "town/map.h"
#include "shared/direction.h"

void decrease_town_map_x_angle_then_release(TownMapBody *body) {
    WindowModel *model;
    WindowModel *rotated_model;

    rotated_model = body->draw.render.model;
    rotated_model->rotation.vx -= ANGLE_STEP;
    model = body->draw.render.model;
    if (model->rotation.vx < -ANGLE_HALF_TURN) {
        model->rotation.vx = -ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}
