#include "common.h"
#include "dungeon/monster/metal.h"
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
#include "dungeon/actor/state_ids.h"

/* Metal hits immediately if the attack starts off screen. Otherwise the hit is timed for the
 * second tick of the strike. The base cost is 1 MP. */
void update_metal_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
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
            SELECT_VIEW_FRAMES(sprite, metal_attack_direction_frames, actor->creature.facing);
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
        if (++body->action_timer == 2) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 8 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case ACTOR_TIMED_ATTACK_STRIKE:
        if (++body->action_timer == 2) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_TIMED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_without_special;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
