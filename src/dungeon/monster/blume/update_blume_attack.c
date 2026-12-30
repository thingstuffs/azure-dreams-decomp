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
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/blume.h"
#include "dungeon/actor/state_ids.h"

/* Runs Blume's attack: winds up and strikes (at once off screen), then spends 1 MP and returns to its action
 * dispatch. */
void update_blume_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_START:
        body->action_timer++;
        if (body->action_timer != 4 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, blume_strike_direction_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer != 4 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_with_special;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
