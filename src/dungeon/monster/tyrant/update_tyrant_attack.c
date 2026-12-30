#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/update_tyrant_attack.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/monster/tyrant/actions.h"
#include "shared/audio_commands.h"

/* Runs Tyrant's attack: strikes after 4 ticks, or 10 when wild (at once off screen), then spends 1 MP, or 8 when
 * wild, and resumes its behavior. */
void update_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 ticks_left;
    s32 state;
    s32 mp_cost;
    u8 *facing_frames;

    state = body->action_phase;
    ticks_left = body->action_timer - 1;
    body->action_timer = ticks_left;
    switch (state) {
    case ACTOR_LONG_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_LONG_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        if (body->action_state_flags & TYRANT_WILD) {
            sprite->frameTable = tyrant_attack_hold_frames;
            ticks_left = 10;
        } else {
            sprite->frameTable = tyrant_attack_direction_frames;
            ticks_left = 4;
        }
        body->action_timer = ticks_left;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                            0);
        body->action_phase++;
        return;
    case ACTOR_LONG_ATTACK_STRIKE:
        if (ticks_left > 0)
            return;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase = ACTOR_LONG_ATTACK_FINISH;
        return;
    case ACTOR_LONG_ATTACK_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0)
            return;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        mp_cost = MP_POINTS(1);
        if (body->action_state_flags & TYRANT_WILD)
            mp_cost = MP_POINTS(8);
        spend_actor_mp(actor, mp_cost);
        body->action_callback.handler = update_tyrant_turn;
        g_dungeon_status.active_actor = NULL;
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
