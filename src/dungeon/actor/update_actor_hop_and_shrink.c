#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/globals.h"


typedef struct S_800AB538_1 {
    u8 pad_00[0x1C];
    s32 unk_1C;
    u8 pad_20[0x68];
    u16 unk_88;
    u16 unk_8A;
} S_800AB538_1;   /* p3 in update_actor_hop_and_shrink */



/* Move toward the target while shrinking, then mark the animation complete. */
s32 update_actor_hop_and_shrink(void *animation, ObjectPosition *motion, SpriteFrameState *scale, void *render_arg)
{
    S_800AB538_1 *render = render_arg;
    s32 move_frames;
    s16 frames_left;
    s32 height_offset;
    u16 scale_value;
    s32 state;
    s32 next_state;

    state = ((ActorRecord *)animation)->action_phase;
    switch (state) {
    case 0:
        ((ActorRecord *)animation)->action_timer = 0x10;
        render->unk_1C &= 0xFFFBFFFF;
        (*(u16 *)((u8 *)animation + 0x98)) |= 8;
        if (GAME_STATE->log.head.flags & 2) {
            ((ActorRecord *)animation)->action_phase = 2;
            break;
        }
        render->unk_8A = 0x800 / (((ActorRecord *)animation)->action_timer);
        next_state = ((ActorRecord *)animation)->action_phase + 1;
        ((ActorRecord *)animation)->action_phase = next_state;
        break;
    case 1:
        move_frames = (((ActorRecord *)animation)->action_timer) - 2;
        if (move_frames > 0) {
            ObjectPosition *target = &view_reference_entity;

            motion->velocity_x.v =
                ((target->x.w.i - motion->x.w.i) << 16) / move_frames;
            motion->velocity_y.v =
                ((target->y.w.i - motion->y.w.i) << 16) /
                ((((ActorRecord *)animation)->action_timer) - 2);
        } else {
            ObjectPosition *target = &view_reference_entity;

            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            motion->x.unsigned_parts.integer = ((u16)(target->x.w.i));
            motion->y.unsigned_parts.integer = ((u16)(target->y.w.i));
        }

        frames_left = (((ActorRecord *)animation)->action_timer);
        if (frames_left != 0) {
            {
                s16 *target_height = &actor_hop_target_height;

                height_offset = rsin(frames_left << 6) >> 4;
                motion->velocity_z.v =
                    ((*target_height - height_offset - motion->z.w.i) << 16) /
                    (((ActorRecord *)animation)->action_timer);
            }
        }

        scale_value = scale->scale_x - render->unk_8A;
        scale->scale_x = scale_value;
        scale->scale_y = scale_value;

        frames_left = ((ActorRecord *)animation)->action_timer - 1;
        ((ActorRecord *)animation)->action_timer = frames_left;
        if (frames_left < 0) {
    /* MATCH: retain these views for production byte identity. */
            (*(s32 *)((u8 *)motion + 0x14)) = 0;
            render->unk_88 = (u16)actor_hop_target_height;
            motion->z.unsigned_parts.integer = (u16)actor_hop_target_height;
            ((ActorRecord *)animation)->unk_90.parts.high = 0;
            next_state = ((ActorRecord *)animation)->action_phase + 1;
            ((ActorRecord *)animation)->action_phase = next_state;
            break;
        }
        break;
    case 2:
        scale->scale_y = 0;
        scale->scale_x = 0;

        {
            s32 flags = render->unk_1C;

            flags |= 0x800000;
            render->unk_1C = flags;
        }
        break;
    }
    return 0;
}
