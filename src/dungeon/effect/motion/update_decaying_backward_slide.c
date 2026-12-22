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
#include "shared/actor_status_flags.h"

/* actor_render_callbacks[7] receives the same actor in both body slots. */
/* Initializes and slows entity motion, then stops it or moves it to the target tile. */
void update_decaying_backward_slide(ActorRecord *motion_state, ObjectPosition *motion, SpriteFrameState *params, ActorRecord *entity) {
    s32 state;
    s16 initial_delay;
    s32 velocity_x;
    s32 velocity_y;
    u16 delay_2;
    s16 frames_left;

    state = motion_state->action_phase;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v = (-dir_step_x[(entity->movement_facing >> 9) & 7]) << 0xf;
        motion->velocity_y.v = (-dir_step_y[(entity->movement_facing >> 9) & 7]) << 0xf;
        motion_state->action_phase++;
        if (params->flags & SPRITE_OFFSCREEN) {
            void *body;
            DungeonGlobalStatus *shared_state;

            if (entity->hp != 0) {
                motion_state->action_phase = 2;
                return;
            }
        body = entity;
        shared_state = &g_dungeon_status;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if ((shared_state->pending_display_owner) == NODE_HEADER(body)) {
            *(s32 *)&shared_state->pending_display_owner &= 0x7fffffff;
        }
        shared_state->activity_counts.parts.pending_action_count++;
        unlink_entity_node(body);
        NODE_MARK_REMOVE(motion_state);
        return;
        }
        initial_delay = -1;
        if (entity->flags1C & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) {
            initial_delay = 8;
        }
        motion_state->action_timer = initial_delay;
                /* fallthrough */
    case 1:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        if (motion_state->action_timer > 0) {
            u16 delay = motion_state->action_timer;
            motion_state->action_timer = delay - 1;
        } else if (params->flags & SPRITE_ANIM_DONE) {
            motion_state->action_timer = 0;
        }
        if (motion_state->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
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
        NODE_MARK_REMOVE(motion_state);
        return;
        }
        motion_state->action_timer = 8;
        motion_state->action_phase++;
        return;
    case 2:
        frames_left = motion_state->action_timer;
        if (frames_left != 0) {
            s32 pos_y;
            s32 target_y;
            s32 target_x = (s32)params->tile_x << 6;
            s32 pos_x = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_x - pos_x) << 0xf) / frames_left;
            pos_y = motion->y.w.i - 0x20;
            target_y = (s32)params->tile_y << 6;
            motion->velocity_y.v = ((target_y - pos_y) << 0xf) / motion_state->action_timer;
        }
        delay_2 = motion_state->action_timer;
        delay_2 -= 1;
        motion_state->action_timer = delay_2;
        if ((delay_2 << 0x10) > 0) {
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, params->tile_x, params->tile_y);
        if ((g_dungeon_status.pending_display_owner) == NODE_HEADER(entity)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7fffffff;
        }
        motion_state->unk_8C.handler = dispatch_target_action;
        return;
    default:
        return;
    }
}
