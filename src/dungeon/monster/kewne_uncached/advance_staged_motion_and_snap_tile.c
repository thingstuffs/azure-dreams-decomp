#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne_uncached.h"

/* Updates staged motion and snaps to the target tile when the countdown ends. */
void advance_staged_motion_and_snap_tile(ActorRecord *motion_state, ObjectPosition *motion, SpriteFrameState *target, ActorRecord *actor) {
    s16 ticks_left;
    s32 target_pos;
    s32 current_pos;
    u16 next_count;
    s32 active_flag;
    s32 state;

    state = motion_state->action_phase;
    active_flag = 1;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        motion_state->action_phase = (u8)(motion_state->action_phase + 1);
        if (actor->hp == 0) {
            actor->hp = (u8)active_flag;
        }
        if (target->flags & SPRITE_OFFSCREEN) {
            motion_state->action_timer = 0;
            motion_state->action_phase = 2;
            return;
        }
        motion->velocity_x.v = (-(dir_step_x[((u16)actor->movement_facing >> 9) & 7])) << 0xF;
        motion->velocity_y.v = (-(dir_step_y[((u16)actor->movement_facing >> 9) & 7])) << 0xF;
        motion_state->action_timer = 8;
    /* fallthrough */
    case 1:
        motion->velocity_x.v += (dir_step_x[((u16)actor->movement_facing >> 9) & 7]) << 0xA;
        motion->velocity_y.v += (dir_step_y[((u16)actor->movement_facing >> 9) & 7]) << 0xA;
        next_count = (u16)motion_state->action_timer - 1;
        motion_state->action_timer = (s16)next_count;
        if ((next_count << 0x10) <= 0) {
            if (actor->hp == 0) {
                actor->hp = 1;
            }
            motion_state->action_timer = 8;
            motion_state->action_phase = (u8)(motion_state->action_phase + 1);
            return;
        }
        return;
    case 2:
        ticks_left = motion_state->action_timer;
        if (ticks_left != 0) {
            target_pos = (s32)target->tile_x << 6;
            current_pos = motion->x.w.i;
            current_pos -= 0x20;
            motion->velocity_x.v = ((target_pos - current_pos) << 0xF) / ticks_left;
            target_pos = (s32)target->tile_y << 6;
            current_pos = motion->y.w.i;
            current_pos -= 0x20;
            motion->velocity_y.v = ((target_pos - current_pos) << 0xF) / motion_state->action_timer;
        }
        next_count = (u16)motion_state->action_timer - 1;
        motion_state->action_timer = (s16)next_count;
        if ((next_count << 0x10) <= 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, target->tile_x, target->tile_y);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
                motion_state->unk_8C.handler = dispatch_kewne_uncached_actions;
            } else {
                motion_state->unk_8C.handler = dispatch_kewne_uncached_actions;
            }
        }
        return;
    default:
        return;
    }
}
