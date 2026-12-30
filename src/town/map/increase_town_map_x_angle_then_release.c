#include "common.h"
#include "town.h"

#include "town/map/body.h"
#include "shared/direction.h"

/* Turns the town map about X by 45 degrees a tick to 180 degrees, then releases it. */
void increase_town_map_x_angle_then_release(TownMapBody *body, struct ObjectPosition *unused_position,
                                            struct SpriteFrameState *unused_sprite) {
    WindowModel *model;
    WindowModel *rotated_model;

    rotated_model = body->draw.render.model;
    rotated_model->rotation.vx += ANGLE_STEP;
    model = body->draw.render.model;
    if (model->rotation.vx > ANGLE_HALF_TURN) {
        model->rotation.vx = ANGLE_HALF_TURN;
        release_town_map_record(body);
    }
}
