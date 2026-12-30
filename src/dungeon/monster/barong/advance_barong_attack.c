#include "common.h"
#include "dungeon/monster/barong.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"

/* Runs Barong's attack: winds up and strikes (at once off screen), then spends 1 MP and returns to choosing actions. */
void update_barong_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;

    state = body->action_phase;
    if (state > ACTOR_TIMED_ATTACK_FINISH) {
        return;
    }
    switch (state) {
    case ACTOR_TIMED_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_TIMED_ATTACK_FINISH;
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

    case ACTOR_TIMED_ATTACK_WIND_UP:
        if (++body->action_timer == 4 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, barong_attack_frames, actor->creature.facing);
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 7 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case ACTOR_TIMED_ATTACK_SWING:
        body->action_timer = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_TIMED_ATTACK_STRIKE:
        if (++body->action_timer == 7 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }

        if (body->action_timer == 3) {
            play_sound_if_enabled(AUDIO_BARONG_IFRIT_ATTACK);
        }
    /* fallthrough */
    case ACTOR_TIMED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_barong_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    }
}
