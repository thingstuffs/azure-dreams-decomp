#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Advance vertical motion, clamp at the landing height, and bounce or finish. */
void advance_vertical_motion_and_bounce(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 bounces_left;

    position->z.v += position->velocity_z.v;
    if (query_ground_height(position) < position->z.w.i) {
        position->z.w.i = query_ground_height(position);
        bounces_left = actor->work_90 - 1;
        actor->work_90 = bounces_left;
        if (bounces_left <= 0) {
            position->velocity_z.v = 0;
            reset_person_animation_and_script_handler(actor, position, sprite);
            return;
        }
        position->velocity_z.v = WORLD_UNITS(-10);
        actor->handler = &rise_until_apex_then_advance_position;
        return;
    }
    add_vertical_gravity(position);
}
