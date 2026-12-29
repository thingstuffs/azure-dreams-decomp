#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the attack. */
enum HikewneAttackPhase {
    HIKEWNE_ATTACK_PAUSE = 0, /* wait five ticks; off screen go on at once */
    HIKEWNE_ATTACK_WAIT_BOB_END = 1, /* wait for the bob offset to be 0 (no wait off screen); set the attack frames */
    HIKEWNE_ATTACK_STRIKE = 2, /* do the damage at tick 9, off screen at once */
    HIKEWNE_ATTACK_STEP_ON = 3, /* reset the timer and go on to FINISH in the same tick */
    HIKEWNE_ATTACK_FINISH = 4, /* end the animation, spend MP, give control back */
};

/* Runs Hikewne's attack: after a short pause and landing, resolves the strike (at once off screen), then spends 1 MP
 * and returns to its behavior. */
void update_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    u8 state;
    s16 timer;

    state = body->action_phase;
    if (state > HIKEWNE_ATTACK_FINISH) {
        return;
    }
    switch (state) {
    case HIKEWNE_ATTACK_PAUSE:
        timer = body->action_timer++;
        if (timer < 4 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case HIKEWNE_ATTACK_WAIT_BOB_END:
        if (body->action_work.parts.high != 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, hikewne_attack_direction_frames, actor_data->creature.facing);
        state = body->action_phase;
        body->action_timer = 0;
        body->action_work.parts.high = 0;
        body->action_count = 0;
        body->action_phase = state + 1;
        return;

    case HIKEWNE_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer == 9 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor_data, sprite, actor_data->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer != 6) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        return;

    case HIKEWNE_ATTACK_STEP_ON:
        body->action_timer = 0; body->action_phase++;
    /* fallthrough */
    case HIKEWNE_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor_data, MP_POINTS(1));
        body->action_callback.handler = update_hikewne_actor_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor_data);
        actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
}
