#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/saber_action_frames.h"

/* ActorRecord.action_phase of the attack. */
enum SaberAttackPhase {
    SABER_ATTACK_BEGIN = 0, /* start the count; off screen do the damage at once and go to FINISH */
    SABER_ATTACK_WIND_UP = 1, /* wait four ticks, then set the attack frames; off screen go on at once */
    SABER_ATTACK_STRIKE = 2, /* do the damage at tick 9, off screen at once */
    SABER_ATTACK_HOLD = 3, /* hold a frame until tick 15; off screen go on at once */
    SABER_ATTACK_FINISH = 4, /* wait for the end of the frames, then spend MP, give control back */
};

/* Saber strikes at once off screen. Otherwise it winds up, strikes and holds the pose. It pays a base 1 MP before resuming its
 * behavior. */
void update_saber_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case SABER_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = SABER_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case SABER_ATTACK_WIND_UP:
        if (++body->action_timer == 4 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, saber_timed_action_direction_frames, actor->creature.facing);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case SABER_ATTACK_STRIKE:
        if (++body->action_timer == 9 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 6) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            return;
        }
        return;

    case SABER_ATTACK_HOLD:
        if (++body->action_timer == 6) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 15 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case SABER_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = saber_behavior_entry;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    /* fallthrough */
    default:
        return;
    }
}
