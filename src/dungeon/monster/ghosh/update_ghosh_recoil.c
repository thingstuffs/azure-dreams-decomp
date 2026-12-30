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

/* Applies the HP change with a damped recoil and recenters the actor; at zero HP starts the defeat sequence in mode
 * 0, else just resumes its actions. */
void update_ghosh_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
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
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            if (body->tail.scratch.ghosh.mode != GHOSH_END_NOT_PENDING) {
                body->action_phase = 0;
                body->action_callback.handler = update_main_actor_action_and_facing;
                return;
            }
            body->action_phase = 0;
            begin_actor_defeat_with_frames(body, position, sprite, ghosh_defeat_direction_frames);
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
            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer >= 7) {
            position->velocity_x.v /= 4;
            position->velocity_y.v /= 4;
            return;
        }
        timer_ending = timer < 2;
        if (!timer_ending) {
            position->velocity_x.v = position->velocity_y.v = 0;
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
        body->action_timer = timer;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        timer = body->action_timer;
        if (timer != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / timer;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        }
        saved_timer = body->action_timer;
        next_timer = saved_timer - 1;
        shifted_timer = saved_timer << 16;
        body->action_timer = next_timer;
        if (shifted_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            if (body->tail.scratch.ghosh.mode == GHOSH_END_NOT_PENDING) {
                body->action_phase = 0;
                begin_actor_defeat_with_frames(body, position, sprite, ghosh_defeat_direction_frames);
                return;
            } else {
                ActorActionHandler resume = update_main_actor_action_and_facing;
                body->action_phase = 0;
                body->action_callback.handler = resume;
                return;
            }
        }
        if (sprite->frameTable == ghosh_hurt_direction_frames) {
            if (body->tail.scratch.ghosh.phase == GHOSH_INITIAL_STANCE) {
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
