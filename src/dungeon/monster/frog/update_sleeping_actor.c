#include "engine/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "slus.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/motion.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Runs a sleeping actor: it waits through its turns, may wake by chance near the player and returns to normal once
 * the sleep ends. */
void update_sleeping_frog(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SpriteSourceEntry **direction_table;
            DungeonGlobalStatus *system_base;

            direction_table = actor_action_frames;
            sprite->frameTable = direction_table;
            select_record_entry_and_value(sprite,
                                          direction_table[VIEW_DIRECTION(actor->creature.facing)],
                                          0);
            system_base = &g_dungeon_status;
            system_base->activity_counts.parts.pending_action_count--;
            body->action_phase++;
        }
        return;
    case ACTOR_REST_WAIT:
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((actor->creature.hp_delta != 0) &&
            (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0)) {
            return;
        }

        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, position, sprite, actor);
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_actor_until_set_down(body, position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *reference_sprite;
            s8 room_index;

            reference_sprite = &reference_tile_object;
            room_index = sprite->room_index;
            if ((((room_index == reference_sprite->room_index) &&
                  (room_index >= 0)) ||
                 (get_tile_chebyshev_distance(reference_sprite, sprite) < WAKE_RANGE_TILES)) &&
                ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0)) {
                end_actor_status_effects(actor, STATUS_SLEEP);
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SpriteSourceEntry **direction_table;

            direction_table = actor_action_frames;
            sprite->frameTable = direction_table;
            select_record_entry_and_value(sprite,
                                          direction_table[VIEW_DIRECTION(actor->creature.facing)],
                                          0);
        } else {
            return;
        }

        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *system_base = &g_dungeon_status;

            system_base->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        break;
    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        break;
    default:
        return;
    }

    actor->creature.state_flags &= ~ACTOR_ASLEEP;
    body->action_callback.handler = update_frog_turn;
}
