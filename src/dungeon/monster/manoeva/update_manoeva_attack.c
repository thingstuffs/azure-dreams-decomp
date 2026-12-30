#include "common.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "dungeon/monster/manoeva.h"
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

#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Runs Manoeva's attack and resolves its damage (at once off screen), then spends 1 MP and returns to its behavior. */
void update_manoeva_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 sprite_flags;
    s32 state;

    state = body->action_phase;
    switch (state) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_state_flags |= ACTION_ABILITY_ALLOWED;
        body->action_phase++;
                        /* fall through */
    case ACTOR_ATTACK_WIND_UP:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        if (sprite_flags & SPRITE_ANIM_DONE) {
            position->velocity_x.v =
                position->velocity_y.v =
                    position->velocity_z.v = 0;
            SELECT_VIEW_FRAMES(sprite, manoeva_stopped_action_frames, actor->creature.facing);
            create_action_sprite_effect(NODE_HEADER(body));
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
            return;
        }
        break;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;

        if (body->action_timer == 2 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, manoeva_action_finish_direction_frames, actor->creature.facing);
            body->action_phase++;
            body->action_state_flags &= (0xFFFF & ~ACTION_ABILITY_ALLOWED);
            return;
        }
        break;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_manoeva_turn;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            advance_status_timers(actor);
        }
    }
}
