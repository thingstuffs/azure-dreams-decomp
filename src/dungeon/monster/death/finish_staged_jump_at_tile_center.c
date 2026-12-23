#include "common.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"


/* Updates a staged jump animation and returns the actor to its tile center. */
void finish_staged_jump_at_tile_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 target_x_2;
    s32 current_x_2;
    s32 target_y_2;
    s32 current_y_2;
    s16 timer_2;

    switch (body->action_phase) {

    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 5;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (body->action_data.height != 0) {
            return;
        }
        sprite->frameTable = death_leap_windup_direction_frames;
        select_sprite_entry(sprite,
            death_leap_windup_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case 1:
        timer = body->action_timer--;
        if (timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = death_frame_set_4;
        select_sprite_entry(sprite,
            death_frame_set_4[VIEW_DIRECTION(actor->facing)],
            0);
        play_sound_if_enabled(0x707);
        body->action_timer = 6;
        body->tail.scratch.death.velocity = 0x80000;
        body->tail.scratch.death.acceleration = -0x20000;
        body->action_phase++;
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->facing)] << 18;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->facing)] << 18;
        return;

    case 2:
        body->action_data.height += body->tail.scratch.death.velocity;
        body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
        if (body->action_timer < 2) {
            motion->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->facing)] << 19;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->facing)] << 19;
        }
        timer = body->action_timer--;
        if (timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        body->action_phase++;
        play_sound_if_enabled(0x804);
        return;

    case 3:
        body->action_data.height += body->tail.scratch.death.velocity;
        body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = death_frame_set_5;
        select_sprite_entry(sprite,
            death_frame_set_5[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_data.height = 0;
        return;

    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = death_frame_set_6;
        select_sprite_entry(sprite,
            death_frame_set_6[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_timer = 4;
        body->action_data.height = 0;
        body->action_phase++;
        target_x_2 = sprite->tile_x << 6;
        current_x_2 = motion->x.w.i - TILE_SIZE / 2;

        motion->velocity_x.v = ((target_x_2 - current_x_2) << 16)
        / body->action_timer;
        target_y_2 = sprite->tile_y << 6;
        current_y_2 = motion->y.w.i - TILE_SIZE / 2;

        motion->velocity_y.v = ((target_y_2 - current_y_2) << 16)
        / body->action_timer;
        return;

    case 5:
        timer_2 = body->action_timer;

        if (timer_2 != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 16) / timer_2;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16)
            / body->action_timer;
        }
        body->action_timer--;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = death_action_resume_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->x.w.i = (sprite->tile_x << 6) + TILE_SIZE / 2;
        motion->y.w.i = (sprite->tile_y << 6) + TILE_SIZE / 2;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
