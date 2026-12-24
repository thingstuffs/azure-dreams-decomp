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
#include "dungeon/level/terrain_surface_height_api.h"


/* ActorRecord.action_phase of the attack with a leap. */
enum DeathLeapPhase {
    DEATH_LEAP_BEGIN = 0, /* wait for the height to reach 0; off screen do the damage at once and go to RETURN */
    DEATH_LEAP_WIND_UP = 1, /* wait nine ticks or until the frames end, then take off */
    DEATH_LEAP_LEAP = 2, /* leap for seven ticks or until the frames end, first back, then forward, and do the damage */
    DEATH_LEAP_FALL = 3, /* fall until the end of the frames */
    DEATH_LEAP_LAND = 4, /* play the landing frames */
    DEATH_LEAP_RETURN = 5, /* glide to the tile centre, spend MP, give control back */
};

/* Updates a staged jump animation and returns the actor to its tile center. */
void finish_staged_jump_at_tile_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 target_x_2;
    s32 current_x_2;
    s32 target_y_2;
    s32 current_y_2;
    s16 timer_2;

    switch (body->action_phase) {

    case DEATH_LEAP_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = DEATH_LEAP_RETURN;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (body->action_data.height != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_leap_windup_direction_frames, actor->facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case DEATH_LEAP_WIND_UP:
        timer = body->action_timer--;
        if (timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_frame_set_4, actor->facing);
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

    case DEATH_LEAP_LEAP:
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

    case DEATH_LEAP_FALL:
        body->action_data.height += body->tail.scratch.death.velocity;
        body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_frame_set_5, actor->facing);
        body->action_phase++;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_data.height = 0;
        return;

    case DEATH_LEAP_LAND:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_frame_set_6, actor->facing);
        body->action_timer = 4;
        body->action_data.height = 0;
        body->action_phase++;
        target_x_2 = tile_origin(sprite->tile_x);
        current_x_2 = motion->x.w.i - TILE_SIZE / 2;

        motion->velocity_x.v = ((target_x_2 - current_x_2) << 16)
        / body->action_timer;
        target_y_2 = tile_origin(sprite->tile_y);
        current_y_2 = motion->y.w.i - TILE_SIZE / 2;

        motion->velocity_y.v = ((target_y_2 - current_y_2) << 16)
        / body->action_timer;
        return;

    case DEATH_LEAP_RETURN:
        timer_2 = body->action_timer;

        if (timer_2 != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 16) / timer_2;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16)
            / body->action_timer;
        }
        body->action_timer--;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_death_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->x.w.i = tile_center(sprite->tile_x);
        motion->y.w.i = tile_center(sprite->tile_y);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
