#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"

#include "dungeon/monster/stealth.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"


#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/*
 * Runs Stealth's directional attack: the strike comes two ticks after the wind-up, or at once off screen. Then it
 * recenters, spends MP and updates its status.
 */
void perform_stealth_directional_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation,
    ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (animation->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(animation, stealth_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer != 2) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        return;
    case ACTOR_ATTACK_FINISH:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, animation->tile_x, animation->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_monster_actions_with_special;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);
        return;
    default:
        return;
    }
}
