#include "dungeon/monster/grineut/path_motion.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
/* Pulunpa map selection and actor action and animation updates. */
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/pulunpa_frames.h"
#include "dungeon/monster/pulunpa_frame_set_3.h"

#include "dungeon/monster/pulunpa.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/*
 * Installs the supplied sprite direction map and selects its eight-way entry using creature facing
 * relative to the camera.
 */
static __inline__ void set_map(SpriteFrameState *sprite, ActorRecord *creature, u8 *direction_map) {
    sprite->frameTable = direction_map;
    select_sprite_entry(sprite, direction_map[VIEW_DIRECTION(creature->facing)], 0);
}

/* Updates dungeon creature actions, facing direction, and animation. */
/* Dispatches alternate Pulunpa's movement and target actions, handles turn processing, and restores its
 * idle frames. */
void update_pulunpa_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature) {
    u16 direction_aux;
    s32 status_flags;
    s8 tile_index;
    u16 action_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        func_80174924(actor, position, sprite, creature);
        return;
    }
    if (creature->mp == 0) {
        advance_actor_pending_action(actor, position, sprite, creature);
        if (sprite->frameTable == pulunpa_frame_set_3) {
            return;
        }
        set_map(sprite, creature, pulunpa_reset_direction_frames);
        return;
    }
    if (creature->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == pulunpa_frame_set_3) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            creature->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, &pulunpa_reset_direction_frames) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (creature->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, creature);
            return;
        }
        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != pulunpa_frame_set_2) {
                set_map(sprite, creature, pulunpa_frame_set_2);
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (creature->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, &pulunpa_hurt_direction_frames) != 0) {
                return;
            }
        }
        if (creature->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, position, sprite, creature);
            update_pulunpa_parent_motion(actor, position, sprite, creature);
            return;
        }
        if (can_entity_gain_level(creature) != 0) {
            process_selected_actor_record(actor, position, sprite, creature);
        }
    }
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;
    if (creature->pending_turn_updates > 0) {
        if (creature->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(creature);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) {
            choose_heading_and_advance_actor(actor, position, sprite, creature);
            return;
        }
        if (!(creature->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(creature, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (select_pulunpa_action(actor, position, sprite, 0) == 0) {
                return;
            }
            action_flags = creature->action_flags | ACTOR_ACTION_AUTOMATIC;
            creature->action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                choose_heading_and_advance_actor(actor, position, sprite, creature);
                return;
            }
        }
        switch (creature->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_SPECIAL:
            if (select_nearby_target_and_start_action(actor, position, sprite, creature) != 0) {
                return;
            }
            choose_heading_and_advance_actor(actor, position, sprite, creature);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(creature);
            return;
        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_heading_and_advance_actor(actor, position, sprite, creature);
            return;
        }
    }
    status_flags = creature->flags1C;
    if (!(status_flags & ACTOR_PLAYER_SIDE)) {
        if (tile_index >= 0 && (dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM)) {
        } else if (!(status_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
            if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                creature->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
            }
        }
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    if (sprite->frameTable == pulunpa_frame_set_2) {
        return;
    }
    set_map(sprite, creature, pulunpa_frame_set_2);
}
