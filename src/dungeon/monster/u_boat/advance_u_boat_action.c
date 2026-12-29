#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/u_boat_frames.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"



#include "dungeon/monster/u_boat.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Keeps U-Boat asleep, handling damage, pushes, lifts and its turns, until it wakes; then it hovers again and returns
 * to its behavior. */
void update_sleeping_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    u16 height_offset;
    u16 bob_offset;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, uboat_sleep_direction_frames, entity->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        dungeon_status = &g_dungeon_status;
        if (dungeon_status->flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
                return;
            }
        }
        if (entity->creature.mp == 0) {
            if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, position, sprite, entity);
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }
        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, entity);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, entity);
            height_offset = body->height_offset.parts.high;
            bob_offset = body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = height_offset - bob_offset;
            update_u_boat_parent_motion(body, position, sprite, entity);
            return;
        }
        if (entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            ActorRecord *primary_actor = primary_actor_record;

            if (move_actor_after_in_turn_order(entity,
                    NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 room_index = sprite->room_index;

            if (((room_index == origin->room_index) && (room_index >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) {
                if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(entity, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, u_boat_motion_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_callback.handler = update_actor_turn_and_action;
            return;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;
    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_actor_turn_and_action;
        return;
    default:
        return;
    }
}
