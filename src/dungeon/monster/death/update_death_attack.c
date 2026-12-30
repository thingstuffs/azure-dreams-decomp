#include "common.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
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

/* Runs Death's leap attack: winds up, leaps and strikes, lands and slides back to its tile center, then spends 1 MP. */
void update_death_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s16 timer_2;

    switch (body->action_phase) {

    case DEATH_LEAP_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = DEATH_LEAP_RETURN;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        if (body->action_data.height != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_leap_windup_direction_frames, actor->creature.facing);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case DEATH_LEAP_WIND_UP:
        timer = body->action_timer--;
        if (timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_leap_launch_direction_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_ATTACK_LAUNCH);
        body->action_timer = 6;
        body->tail.scratch.death.velocity = 0x80000;
        body->tail.scratch.death.acceleration = -0x20000;
        body->action_phase++;
        position->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 18;
        position->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 18;
        return;

    case DEATH_LEAP_LEAP:
        body->action_data.height += body->tail.scratch.death.velocity;
        body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
        if (body->action_timer < 2) {
            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 19;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 19;
        }
        timer = body->action_timer--;
        if (timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        return;

    case DEATH_LEAP_FALL:
        body->action_data.height += body->tail.scratch.death.velocity;
        body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_leap_land_direction_frames, actor->creature.facing);
        body->action_phase++;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_data.height = 0;
        return;

    case DEATH_LEAP_LAND:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, death_leap_recover_direction_frames, actor->creature.facing);
        body->action_timer = 4;
        body->action_data.height = 0;
        body->action_phase++;
        position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / body->action_timer;
        position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        return;

    case DEATH_LEAP_RETURN:
        timer_2 = body->action_timer;

        if (timer_2 != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / timer_2;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        }
        body->action_timer--;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_death_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        position->velocity_x.v = position->velocity_y.v = 0;
        position->x.w.i = tile_center(sprite->tile_x);
        position->y.w.i = tile_center(sprite->tile_y);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
