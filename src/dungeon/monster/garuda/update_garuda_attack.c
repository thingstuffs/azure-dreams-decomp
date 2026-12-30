#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/garuda.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/garuda/direction_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Garuda strikes two ticks after winding up or immediately offscreen, then recenters, pays a base cost of 1 MP and
 * advances status timers. */
void update_garuda_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            break;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, garuda_attack_stop_frames, actor->creature.facing);
        body->action_phase++;
        body->action_timer = 0;
        break;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer != 2) {
            break;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        break;
    case ACTOR_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_garuda_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            break;
        }
        actor_update_node_cursor = NODE_HEADER(actor);
        break;
    }
}
