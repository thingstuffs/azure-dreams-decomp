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
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* actor_render_callbacks[7] receives the same actor in both body slots. */
/* Slides a struck actor backwards, then removes it if its HP is 0, else centers it on its tile and hands over to
 * update_manoeva_item_disguise_and_fade. */
void update_manoeva_item_disguise_recoil(ActorRecord *motion_state, ObjectPosition *motion, SpriteFrameState *sprite,
                                         ActorRecord *entity) {
    s16 initial_delay;
    s16 frames_left;

    switch (motion_state->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v = (-dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)]) << 15;
        motion->velocity_y.v = (-dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)]) << 15;
        motion_state->action_phase++;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            ActorRecord *body;
            DungeonGlobalStatus *shared_state;

            if (entity->creature.hp != 0) {
                motion_state->action_phase = ACTOR_RECOIL_SETTLE;
                return;
            }
            body = entity;
            shared_state = &g_dungeon_status;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (shared_state->pending_display_owner == NODE_HEADER(body)) {
                shared_state->pending_display_owner = DISPLAY_OWNER_DONE(shared_state->pending_display_owner);
            }
            shared_state->activity_counts.parts.pending_action_count++;
            unlink_entity_node(body);
            NODE_MARK_REMOVE(motion_state);
            return;
        }
        initial_delay = RECOIL_WAIT_FOR_ANIMATION;
        if (entity->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) {
            initial_delay = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        motion_state->action_timer = initial_delay;
                /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        if (motion_state->action_timer > RECOIL_WAIT_DONE) {
            u16 delay = motion_state->action_timer;
            motion_state->action_timer = delay - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            motion_state->action_timer = RECOIL_WAIT_DONE;
        }
        if (motion_state->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (entity->creature.hp == 0) {
            ActorRecord *body = entity;
            DungeonGlobalStatus *shared_state = &g_dungeon_status;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (shared_state->pending_display_owner == NODE_HEADER(body)) {
                shared_state->pending_display_owner = DISPLAY_OWNER_DONE(shared_state->pending_display_owner);
            }
            shared_state->activity_counts.parts.pending_action_count++;
            unlink_entity_node(body);
            NODE_MARK_REMOVE(motion_state);
            return;
        }
        motion_state->action_timer = 8;
        motion_state->action_phase++;
        return;
    case ACTOR_RECOIL_SETTLE:
        frames_left = motion_state->action_timer;
        if (frames_left != 0) {
            motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 15) / frames_left;
            motion->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 15) / motion_state->action_timer;
        }
        motion_state->action_timer--;
        if (motion_state->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        motion_state->action_callback.handler = update_manoeva_item_disguise_and_fade;
        return;
    default:
        return;
    }
}
