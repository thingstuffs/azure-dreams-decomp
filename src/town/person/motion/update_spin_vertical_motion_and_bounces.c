#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
void func_800CDE9C(TownObjectRecord *object, ObjectPosition *unusedArg, SpriteFrameState *initValue);     /* extern */
void func_800CDFF8(TownObjectRecord *actor, ObjectPosition *state, SpriteFrameState *output);

/* Update spin and vertical motion, then handle ground contact and remaining bounces. */
void update_spin_vertical_motion_and_bounces(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *context) {
    s16 remaining_bounces;

    entity->heading = (u16) (((u16)entity->heading) + 0x400);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        remaining_bounces = entity->unk_90 - 1;
        entity->unk_90 = remaining_bounces;
        if (remaining_bounces <= 0) {
            motion->velocity_z.v = 0;
            entity->heading = (u16) entity->origin_heading;
            func_800CDE9C(entity, motion, context);
            return;
        }
        if (select_object_setup_path(entity, motion, context) == 0) {
            func_800CDFF8(entity, motion, context);
            return;
        }
    } else {
        add_vertical_gravity(motion);
    }
}
