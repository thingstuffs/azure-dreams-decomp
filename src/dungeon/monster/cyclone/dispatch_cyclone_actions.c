#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/nyuel.h"



#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/cyclone_frames.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Updates actor animation, status, and behavior according to dungeon state. */
void dispatch_cyclone_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 flags_2;
    s16 distance;
    s8 tile_id;
    u16 action_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_path_motion(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        u8 *animations;

        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable == cyclone_direction_frames) {
            return;
        }
        animations = cyclone_wait_direction_frames;
        sprite->frameTable = animations;
        select_sprite_entry(
            sprite,
            animations[VIEW_DIRECTION(actor->facing)],
            0);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == cyclone_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, cyclone_wait_direction_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        u32 flags;
        u16 actor_flags;

        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }

        if (sprite->frameTable != cyclone_move_direction_frames) {
            u8 *animations = cyclone_move_direction_frames;
            sprite->frameTable = animations;
            select_sprite_entry(
                sprite,
                animations[VIEW_DIRECTION(actor->facing)],
                0);
            sprite->frame_ticks = 1;
            body->action_data.halves.high = 0;
            body->tail.scratch.cyclone.correction_count = 0;
        }

        flags = actor->flags1C;

        if (flags & ACTOR_PARALYZED) {
            actor->flags1C = flags & ~ACTOR_HOVERING;
            actor_flags = body->action_state_flags | ACTION_NO_GRAVITY;
        } else {
            actor->flags1C = flags | ACTOR_HOVERING;
            actor_flags = body->action_state_flags & ~ACTION_NO_GRAVITY;
        }
        body->action_state_flags = actor_flags;

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, cyclone_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            body->height_offset.parts.high -= body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.cyclone.correction_count = 0;
            func_80174520(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    }

    tile_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_id;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            update_actor_movement_and_tile_position(body, position, sprite, actor);
            return;
        }
        action_flags = actor->action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                update_actor_movement_and_tile_position(body, position, sprite, actor);
            return;
            }
        }

        switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (check_movement_and_initialize_action(body, position, sprite, actor) != 0) {
                return;
            }
            begin_cyclone_attack(body, position, sprite, actor);
            return;
        case TURN_ACTION_SPECIAL:
            if (actor->flags1C & ACTOR_CONFUSED) {
                s32 behavior_state;
                behavior_state = actor->flags14;
                if ((behavior_state & ACTOR_CONFUSION_ROLLED) == 0) {
                    behavior_state |= ACTOR_CONFUSION_ROLLED;
                    actor->flags14 = behavior_state;
                    actor->facing += (generate_random_value() & 7) << 9;
                }
            }
            switch ((s16)search_ahead_and_start_action(body, position, sprite, actor)) {
            case -1:
            case 1:
                break;
            case 0:
                update_action_state_direction_specific(body, position, sprite, actor);
                return;
            case 2:
                clear_actor_action_flag_and_animate(body, position, sprite, actor);
                return;
            case 3:
                attempt_actor_directional_action(body, position, sprite, actor);
                return;
            }
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            {
                s16 heading = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                ActorRecord *player = primary_actor_record;
                actor->facing = heading;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, cyclone_move_direction_frames, dispatch_cyclone_actions);
                    return;
                }
            }
            /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, cyclone_move_direction_frames, dispatch_cyclone_actions);
            return;
        default:
            update_actor_movement_and_tile_position(body, position, sprite, actor);
            return;
        }
    }

    flags_2 = actor->flags1C;

    if (!(flags_2 & ACTOR_PLAYER_SIDE)) {
        s32 tile_index = tile_id;

        if ((tile_index < 0) ||
            !(dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM)) {
            if (!(flags_2 & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}
