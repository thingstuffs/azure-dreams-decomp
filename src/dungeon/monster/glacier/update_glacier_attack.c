#include "shared/dungeon_status.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/monster/glacier.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/monster/glacier/direction_frames.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Runs Glacier's attack: it winds up and strikes, then spends MP and gives control back to Glacier's behavior. */
void update_glacier_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation,
                           ActorRecord *actor_ptr) {
    ActorRecord *actor;
    s32 state;
    ActorRecord *call_actor;

    state = body->action_phase;
    actor = actor_ptr;
    switch (state) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (animation->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;
    case ACTOR_STAGED_ATTACK_START:
        body->action_timer++;
        if ((body->action_timer == 4) || (animation->flags & SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(animation, glacier_attack_direction_frames, actor->creature.facing);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 4) || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_STAGED_ATTACK_FINISH:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x140);
            call_actor = actor;
            body->action_callback.handler = update_glacier_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(call_actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
