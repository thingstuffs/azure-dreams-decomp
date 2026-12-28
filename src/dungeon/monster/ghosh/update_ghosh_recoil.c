#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"

#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates timed movement, returns the entity to its tile, and restores its animation. */
/* Applies Ghosh's pending HP change, animates damped recoil, then recenters it and updates its action
 * state. */
void update_ghosh_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *actor) {
    s32 state;
    s16 timer;
    s16 next_timer;
    u16 timer_bits;
    s32 timer_ending;
    u8 final_state;
    u16 saved_timer;
    s32 shifted_timer;

    state = body->action_phase;
    switch (state) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 12;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (body->tail.scratch.ghosh.progress.parts.mode != 0) {
                body->action_phase = 0;
                body->action_callback.handler = update_main_actor_action_and_facing;
                return;
            }
            body->action_phase = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, ghosh_defeat_direction_frames);
            return;
        }
        final_state = ACTOR_RECOIL_RETURN_SETTLE;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase = final_state;
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer_bits = --body->action_timer;
        timer = timer_bits;
        if (timer >= 11) {
            motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer >= 7) {
            motion->velocity_x.v /= 4;
            motion->velocity_y.v /= 4;
            return;
        }
        timer_ending = timer < 2;
        if (!timer_ending) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            return;
        }
        if (timer == 1) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer != 0) {
            return;
        }
        timer = 4;
        body->action_timer = timer; body->action_phase++;
        return;
    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        timer = body->action_timer;
        if (timer != 0) {
            motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / timer;
            motion->velocity_y.v = (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / body->action_timer;
        }
        saved_timer = body->action_timer;
        next_timer = saved_timer - 1;
        shifted_timer = saved_timer << 16;
        body->action_timer = next_timer;
        if (shifted_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (body->tail.scratch.ghosh.progress.parts.mode == 0) {
                body->action_phase = 0;
                begin_actor_defeat_with_frames(body, motion, sprite, ghosh_defeat_direction_frames);
                return;
            } else {
                ActorActionHandler resume = update_main_actor_action_and_facing;
                body->action_phase = 0;
                body->action_callback.handler = resume;
                return;
            }
        }
        if (sprite->frameTable == ghosh_hurt_direction_frames) {
            if (body->tail.scratch.ghosh.phase == 0) {
                if (sprite->frameTable != ghosh_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, ghosh_idle_direction_frames, actor->creature.facing);
                }
            } else {
                if (sprite->frameTable != ghosh_post_scene_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, ghosh_post_scene_idle_direction_frames, actor->creature.facing);
                }
            }
        }
        if ((g_dungeon_status.pending_display_owner) == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_main_actor_action_and_facing;
        return;
    }
}
