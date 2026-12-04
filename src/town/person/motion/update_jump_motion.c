#include "town/person/jump_motion.h"
#include "town/person/position.h"
#include "town/person/motion.h"
#include "town/player.h"
#include "town/person/airborne_heading_tables.h"


typedef struct S_800CC070_1 {
    u8 pad_00[0x8];
    Fixed1616 unk_08;
    u8 pad_0C[0x8];
    Fixed1616 unk_14;
} S_800CC070_1;   /* arg1 in update_jump_motion */

#include "town/person/object/initialize_object_entries_api.h"

/* Advances a jump through ascent and descent, clamping the landing height. */
void update_jump_motion(TownObjectRecord *actor, S_800CC070_1 *motion, struct SpriteFrameState *sprite, s16 jump_velocity)
{
    s16 state;

    state = ((s16)actor->sequence_step);
    switch (state) {
    case 0:
        initialize_object_entries(actor, sprite, &D_800D6ABC);
        motion->unk_14.w.i = jump_velocity;
        actor->sequence_step++;
        break;

    case 1:
        motion->unk_08.v += motion->unk_14.v;
        add_vertical_gravity(motion);
        if (motion->unk_14.v >= 0) {
            initialize_object_entries(actor, sprite, &D_800D6AD0);
            actor->sequence_step++;
        }
        break;

    case 2:
        motion->unk_08.v += motion->unk_14.v;
        if (query_lowered_transform_position(motion) < motion->unk_08.w.i) {
            motion->unk_14.v = 0;
            motion->unk_08.w.i = query_lowered_transform_position(motion);
            actor->sequence_step = 0;
            actor->phase++;
        } else {
            add_vertical_gravity(motion);
        }
        break;
    }
}
