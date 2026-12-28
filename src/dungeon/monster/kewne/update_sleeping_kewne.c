#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kewne_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Keeps Kewne asleep, handling damage, pushes, lifts and its turns, until it wakes; then it hovers again and returns
 * to its actions. */
void update_sleeping_hovering_monster(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state) {
    s32 actor_flags;
    u16 value;
    u16 value_offset;
    DungeonGlobalStatus *global_base;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_sleep_direction_frames, actor_state->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
        do {
            actor->action_phase++;
        } while (0);
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
            global_base = &g_dungeon_status;
            if (global_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor_state->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(actor, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (actor_state->creature.mp == 0) {
                if (global_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(actor, position, sprite, actor_state);
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                return;
            }
            actor_flags = actor_state->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(actor, position, sprite, actor_state);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(actor, position, sprite, actor_state);
                value = actor->height_offset.parts.high;
                value_offset = actor->action_work.parts.high;
                actor->action_work.parts.high = 0;
                actor->action_count = 0;
                actor->height_offset.parts.high = value - value_offset;
                update_carried_monster(actor, position, sprite, actor_state);
                return;
            }
            if (actor_state->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor_state) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *owner = primary_actor_record;

                previous_node = owner->creature.previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (move_actor_after_in_turn_order(actor_state,
                        previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_state);
            on_actor_status_updated(actor_state);
            if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 tile = sprite->room_index;

                if (((tile == origin->room_index) && (tile >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                    if (!(generate_random_value() & 7)) {
                        end_actor_status_effects(actor_state, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
                return;
            }
        }
        SELECT_VIEW_FRAMES(sprite, kewne_wake_direction_frames, actor_state->creature.facing);
        actor_state->creature.state_flags |= ACTOR_HOVERING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_callback.handler = dispatch_kewne_actions;
            return;
        }
        actor->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        actor->action_callback.handler = dispatch_kewne_actions;
        return;
    }
}
