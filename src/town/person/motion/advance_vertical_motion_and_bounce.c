#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
extern M2C_UNK person_bounce_handler_address;


/* Advance vertical motion, clamp at the landing height, and bounce or finish. */
void advance_vertical_motion_and_bounce(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *context) {
    u16 bounces_left;

    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        bounces_left = ((u16)actor->unk_90) - 1;
        actor->unk_90 = bounces_left;
        if ((bounces_left << 0x10) <= 0) {
            motion->velocity_z.v = 0;
            apply_object_setup_and_update(actor, motion, context);
            return;
        }
        motion->velocity_z.v = 0xFFF60000;
        actor->handler = &person_bounce_handler_address;
        return;
    }
    add_vertical_gravity(motion);
}
