#include "common.h"

#include "town/map/body.h"

/* Turns the town map about Y by 45 degrees a tick to 180 degrees, then releases it. */
#include "town/map.h"
#include "shared/direction.h"

void increase_town_map_y_angle_then_release(TownMapBody *body) {
    WindowModel *model;
    WindowModel *rotated_model;

    rotated_model = body->draw.render.model;
    rotated_model->rotation.vy += ANGLE_STEP;
    model = body->draw.render.model;
    if (model->rotation.vy > ANGLE_HALF_TURN) {
        model->rotation.vy = ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}

/* The value is checked through a second pointer read from body->draw.render.model, written this way to match the
 * original. */
