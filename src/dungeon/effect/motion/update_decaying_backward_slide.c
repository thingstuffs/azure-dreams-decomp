#include "common.h"
#include "dungeon/effect.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/unlink_entity_node_api.h"

/* actor_render_callbacks[7] receives the same actor in both body slots. */
/* Initializes and slows entity motion, then stops it or moves it to the target tile. */
void update_decaying_backward_slide(ActorRecord *motion_state, ObjectPosition *motion, SpriteFrameState *params, ActorRecord *entity) {
    s32 state;
    s16 initial_delay;
    s32 velocity_x;
    s32 velocity_y;
    s32 biased_dx;
    s32 biased_dy;

    state = motion_state->action_phase;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v = (-dir_step_x[(entity->movement_facing >> 9) & 7]) << 0xf;
        motion->velocity_y.v = (-dir_step_y[(entity->movement_facing >> 9) & 7]) << 0xf;
        motion_state->action_phase++;
        if (params->flags & 0x8000) {
            if (entity->hp != 0) {
                motion_state->action_phase = 2;
                return;
            }
        {
            void *body = entity;
            DungeonGlobalStatus *shared_state = &g_dungeon_status;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if ((shared_state->pending_display_owner) == NODE_HEADER(body)) {
                *(s32 *)&shared_state->pending_display_owner &= 0x7fffffff;
            }
            shared_state->activity_counts.parts.pending_action_count++;
            unlink_entity_node(body);
            NODE_HEADER(motion_state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        return;
        }
        initial_delay = -1;
        if (entity->flags1C & 0x228) {
            initial_delay = 8;
        }
        motion_state->action_timer = initial_delay;
                /* fallthrough */
    case 1:
        velocity_x = motion->velocity_x.v;
        biased_dx = velocity_x;
        if (velocity_x < 0) {
            biased_dx = velocity_x + 3;
        }
        velocity_y = motion->velocity_y.v;
        motion->velocity_x.v = velocity_x - (biased_dx >> 2);
        biased_dy = velocity_y;
        motion->velocity_y.v = velocity_y - (biased_dy / 4);
        if (motion_state->action_timer > 0) {
            u16 delay = motion_state->action_timer;
            motion_state->action_timer = delay - 1;
        } else if (params->flags & 0x6000) {
            motion_state->action_timer = 0;
        }
        if (motion_state->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
        {
            void *body = entity;
            DungeonGlobalStatus *shared_state = &g_dungeon_status;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if ((shared_state->pending_display_owner) == NODE_HEADER(body)) {
                *(s32 *)&shared_state->pending_display_owner &= 0x7fffffff;
            }
            shared_state->activity_counts.parts.pending_action_count++;
            unlink_entity_node(body);
            NODE_HEADER(motion_state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        return;
        }
        motion_state->action_timer = 8;
        motion_state->action_phase++;
        return;
    case 2:
    {
        s16 frames_left = motion_state->action_timer;
        if (frames_left != 0) {
            s32 target_x = (s32)params->tile_x << 6;
            s32 pos_x = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_x - pos_x) << 0xf) / frames_left;
            {
                s32 pos_y = motion->y.w.i - 0x20;
                s32 target_y = (s32)params->tile_y << 6;
                motion->velocity_y.v = ((target_y - pos_y) << 0xf) / motion_state->action_timer;
            }
        }
        {
            u16 delay = motion_state->action_timer;
            delay -= 1;
            motion_state->action_timer = delay;
            if ((delay << 0x10) > 0) {
                return;
            }
        }
    }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, params->tile_x, params->tile_y);
        {
            if ((g_dungeon_status.pending_display_owner) == NODE_HEADER(entity)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7fffffff;
            }
            motion_state->unk_8C.handler = dispatch_target_action;
        }
        return;
    default:
        return;
    }
}
