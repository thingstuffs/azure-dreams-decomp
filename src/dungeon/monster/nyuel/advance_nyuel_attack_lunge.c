#include "common.h"
#include "dungeon/monster/nyuel.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the attack. */
enum NyuelAttackPhase {
    NYUEL_ATTACK_LAUNCH = 0, /* start toward the tile ahead; off screen do the damage at once and go to SETTLE */
    NYUEL_ATTACK_LUNGE = 1, /* slow down until the running frames end */
    NYUEL_ATTACK_WIND_UP = 2, /* slow down until the next frames end */
    NYUEL_ATTACK_STRIKE = 3, /* do the damage at frame 2, or at the end of the frames */
    NYUEL_ATTACK_GLIDE_BACK = 4, /* glide back for a few ticks, until the strike frames end */
    NYUEL_ATTACK_SETTLE = 5, /* glide to the tile centre, wait for the end of the frames, spend MP, give control back */
};

/* Advance Nyuel's lunge attack: dash ahead, strike, return to the tile, then spend a base 1 MP and hand back to
 * Nyuel's behavior. */
void update_nyuel_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 move_ticks;
    s16 settle_ticks;

    switch (body->action_phase) {
    case NYUEL_ATTACK_LAUNCH:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = NYUEL_ATTACK_SETTLE;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_x.v = (dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 20);
        position->velocity_y.v = (dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 20);
        body->action_phase++;
        return;
    case NYUEL_ATTACK_LUNGE:
        position->velocity_x.v >>= 1;
        position->velocity_y.v >>= 1;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, nyuel_attack_wind_up_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case NYUEL_ATTACK_WIND_UP:
        position->velocity_x.v >>= 1;
        position->velocity_y.v >>= 1;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        SELECT_VIEW_FRAMES(sprite, nyuel_attack_strike_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case NYUEL_ATTACK_STRIKE:
        if (sprite->frame_index == 2) {
            if (sprite->flags & SPRITE_ANIM_STEPPED) {
                u16 move_duration;

                resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
                move_duration = 6;
                body->action_timer = move_duration;
                body->action_phase++;
                return;
            }
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, nyuel_attack_settle_direction_frames, actor->creature.facing);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase = NYUEL_ATTACK_SETTLE;
        body->action_timer = 0;
        return;
    case NYUEL_ATTACK_GLIDE_BACK:
        move_ticks = --body->action_timer;
        if (move_ticks > 0) {
            s32 target_x;
            s32 current_x;
            s32 glide_target_y;
            s32 glide_current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 16) / move_ticks;
            glide_target_y = tile_origin(sprite->tile_y);
            glide_current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v = ((glide_target_y - glide_current_y) << 16) / body->action_timer;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, nyuel_attack_settle_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case NYUEL_ATTACK_SETTLE:
        settle_ticks = --body->action_timer;
        if (settle_ticks > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - current_x) << 16) / settle_ticks;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v = ((target_y - current_y) << 16) / body->action_timer;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_nyuel_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        return;
    default:
        return;
    }
}
