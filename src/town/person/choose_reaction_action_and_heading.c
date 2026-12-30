#include "common.h"
#include "shared/entity.h"
#include "engine/window.h"
#include "town/person.h"
#include "shared/direction.h"

/* Stops the actor and runs a random reaction. For action 1 it needs a heading with room in the roam range, else it
 * draws again; after 15 failed draws it takes action 0. */
void choose_reaction_action_and_heading(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    TownIndexedHandler *handlers;
    s32 x_radius;
    s32 y_radius;
    s32 center_y;
    s32 lower_y_radius;
    s32 direction;
    s32 action;
    s32 attempts;

    attempts = 0x10;
    position->velocity_x.v = position->velocity_y.v = 0;
    while (1) {
        attempts -= 1;
        action = 0;
        if (attempts <= 0)
            break;
        action = scale_random_by_limit(3) & 0xFFFF;
        if (action == 1) {
            direction = scale_random_by_limit(ROAM_DIRECTION_COUNT) & 0xFFFF;
            if (direction == ROAM_POSITIVE_X) {
                s32 center_x = actor->origin_x;
                x_radius = actor->roam_range_x;
                if (position->x.w.i < (center_x + x_radius)) {
                    actor->heading = ANGLE_QUARTER_TURN;
                    break;
                }
                continue;
            }
            if (direction == ROAM_POSITIVE_Y) {
                s32 origin_y = actor->origin_y;
                y_radius = actor->roam_range_y;
                if (position->y.w.i < (origin_y + y_radius)) {
                    actor->heading = 0;
                    break;
                }
                continue;
            }
            if (direction == ROAM_NEGATIVE_X) {
                s32 center_x = actor->origin_x;
                s32 lower_x_radius = actor->roam_range_x;
                if ((center_x - lower_x_radius) < position->x.w.i) {
                    actor->heading = 3 * ANGLE_QUARTER_TURN;
                    break;
                }
                continue;
            }
            center_y = actor->origin_y;
            lower_y_radius = actor->roam_range_y;
            if ((center_y - lower_y_radius) < position->y.w.i) {
                actor->heading = ANGLE_HALF_TURN;
                break;
            }
            continue;
        }
        break;
    }
    handlers = reaction_action_handlers;

    handlers[action](actor, position, sprite);
}
