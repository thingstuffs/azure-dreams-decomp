#include "dungeon/monster/kewne.h"
#include "dungeon/monster/action_entries.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/player/object.h"



#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"

#include "dungeon/monster/battnel.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon/monster/battnel_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Update actor behavior, facing, and animation from dungeon state. */
/* Selects Battnel's movement, attacks, spells, and turn processing, with a ten-tick transition back to its
 * idle frames. */
void update_battnel_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *anim_table;
    s8 room_id;
    u16 direction_aux;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable == battnel_sleep_direction_frames) {
            return;
        }
        sprite->frameTable = battnel_frame_set;
        select_sprite_entry(sprite,
            battnel_frame_set[VIEW_DIRECTION(actor->facing)],
            0);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == battnel_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, battnel_frame_set)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {

            if (sprite->frameTable != battnel_direction_frames) {
                s32 anim_delay = 10;

                body->action_data.halves.low = anim_delay;
                sprite->frameTable = battnel_idle_transition_direction_frames;
                select_sprite_entry(sprite,
                    battnel_idle_transition_direction_frames[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, battnel_hurt_direction_frames)) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            func_80173AC0(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_arachne_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(body, position, sprite, 0) == 0) {
                return;
            }
            actor->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                choose_arachne_move(body, position, sprite, actor);
                return;
            }
        }

        switch ((actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {
        case TURN_ACTION_ATTACK - 1:
        case TURN_ACTION_SPECIAL - 1:
            if (try_dragon_attack(body, position, sprite, actor) == 0) {
                begin_dragon_attack(body, position, sprite, actor);
            }
            return;

        case TURN_ACTION_COMBINED_1 - 1:
        case TURN_ACTION_COMBINED_2 - 1:
        case TURN_ACTION_COMBINED_3 - 1:
            {
                ActorRecord *global_actor;
                s32 direction;

                direction = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &direction_aux);
                global_actor = primary_actor_record;
                actor->facing = direction;
                if (global_actor->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, battnel_spell_direction_frames, update_battnel_turn_action);
                    return;
                }
            }

        /* fallthrough */
        case TURN_ACTION_WAIT - 1:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1 - 1:
        case TURN_ACTION_ABILITY_2 - 1:
        case TURN_ACTION_ABILITY_3 - 1:
            begin_actor_spell_action(body, position, sprite, battnel_spell_direction_frames, update_battnel_turn_action);
            return;

        case TURN_ACTION_UNUSED - 1:
        case TURN_ACTION_SPECIAL_2 - 1:
        case TURN_ACTION_MOVE - 1:
        default:
            choose_arachne_move(body, position, sprite, actor);
            return;

        }
    }

    if (!(actor->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(sprite->tile_x,
                    sprite->tile_y, reference_tile_object.tile_x,
                    reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_aux);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    anim_table = battnel_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    body->action_data.halves.low--;
    if (body->action_data.halves.low > 0) {
        return;
    }
    body->action_data.halves.low = -1;

    sprite->frameTable = anim_table;
    select_sprite_entry(sprite,
        anim_table[VIEW_DIRECTION(actor->facing)],
        0);
}
