#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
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
#include "dungeon/actor/state.h"

#include "dungeon/monster/cyclone.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Runs Cyclone's sleep: gets a 1 in 8 chance to wake on turns taken near the player, then hovers again and returns to
 * its actions. */
void update_sleeping_cyclone(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {

    s32 actor_flags;
    u16 height_offset;
    u16 bob_offset;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            break;
        }
        SELECT_VIEW_FRAMES(sprite, cyclone_sleep_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        break;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, cyclone_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = update_cyclone_turn;
                break;
            }
            body->action_phase++;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            break;
        } else {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                break;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    break;
                }
            }
            if (actor->creature.mp == 0) {
                if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    break;
                }
                begin_actor_out_of_mp(body, position, sprite, actor);
                break;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                break;
            }
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                break;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                height_offset = body->height_offset.parts.high;
                bob_offset = body->action_data.halves.high;
                body->action_data.halves.high = 0;
                body->tail.scratch.cyclone.correction_count = 0;
                body->height_offset.parts.high = height_offset - bob_offset;
                update_carried_monster(body, position, sprite, actor);
                break;
            }
            if (actor->creature.pending_turn_updates == 0) {
                break;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *owner = primary_actor_record;

                if (move_actor_after_in_turn_order(actor,
                                                   NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                    break;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *origin = &reference_tile_object;
                s8 room_index = sprite->room_index;

                if (((room_index == origin->room_index) && (room_index >= 0)) ||
                    (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                break;
            }
        }
        SELECT_VIEW_FRAMES(sprite, cyclone_wake_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_cyclone_turn;
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        break;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *activity_status;

            activity_status = &g_dungeon_status;
            activity_status->activity_counts.parts.pending_action_count--;
            body->action_callback.handler = update_cyclone_turn;
        } else {
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
            create_randomized_motion_object(body, position);
        }
        break;
    }
}
