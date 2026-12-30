#include "dungeon/monster/weadog_frames.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/weadog.h"
#include "dungeon/actor/state_ids.h"


/* Times Weadog's attack animation and damage around sprite pauses, then spends MP and restores the action
 * callback. */
void update_weadog_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *call_actor;
    SpriteFrameState *call_sprite;

    switch (body->action_phase) {
    default:
        return;

    case ACTOR_TIMED_ATTACK_BEGIN:
    {
        call_actor = actor;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_TIMED_ATTACK_FINISH;
            call_sprite = sprite;
            call_sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(call_actor, call_sprite, call_actor->creature.facing,
                                              ATTACK_ADJACENT_TILE);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, weadog_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case ACTOR_TIMED_ATTACK_WIND_UP:
        if (++body->action_timer == 5) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        return;

    case ACTOR_TIMED_ATTACK_SWING:
        if (++body->action_timer == 6 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
            return;
        }
        return;

    case ACTOR_TIMED_ATTACK_STRIKE:
        if (++body->action_timer == 5 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 12 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        call_actor = actor;
        if (body->action_timer == 1 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            call_sprite = sprite;
            resolve_attack_damage_and_effects(call_actor, call_sprite, call_actor->creature.facing,
                                              ATTACK_ADJACENT_TILE);
            return;
        }
        return;

    case ACTOR_TIMED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_with_special;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
