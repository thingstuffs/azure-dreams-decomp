#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "dungeon/level.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/monster/grineut/path_motion.h"

#include "dungeon/monster/killer_frames.h"
#include "dungeon/monster/killer.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

/* Updates the entity action, facing direction, and animation from dungeon state. */
#include "dungeon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

void update_dungeon_entity_action_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *anim_table;
    s8 tile_record;
    s32 direction_aux;
    u32 dungeon_flags = g_dungeon_status.flags;

    if (dungeon_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable != bank_actor_action_frames) {
            sprite->frameTable = bank_actor_default_frames;
            select_sprite_entry(sprite,
                bank_actor_default_frames[VIEW_DIRECTION(actor->facing)],
                0);
        }
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == bank_actor_action_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, bank_actor_default_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {

            anim_table = killer_slot_f_default_frames;
            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, killer_slot_f_ready_action_direction_frames)) {
                    return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            update_kewne_parent_motion(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    }

    tile_record = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_record;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y) {
            choose_block_move_slot_a(body, position, sprite, actor);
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
                choose_block_move_slot_a(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_SPECIAL:
            body->action_state_flags |= 0x8000;
        /* fall through */
        case TURN_ACTION_ATTACK:
            if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                if ((actor->action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_ATTACK) {
                    body->action_state_flags &= 0x7FFF;
                }
            }
            if (validate_direction_and_initialize_action(body, position, sprite, actor) == 0) {
                begin_killer_attack_action(body, position, sprite, actor);
                    return;
            }
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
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
                    begin_actor_spell_action(body, position, sprite, killer_slot_f_spell_direction_frames, update_dungeon_entity_action_and_facing);
                    return;
                }
            }
        /* fall through */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, killer_slot_f_spell_direction_frames, update_dungeon_entity_action_and_facing);
            return;
        default:
            choose_block_move_slot_a(body, position, sprite, actor);
            return;
        }
    } else if (!(actor->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 record_index = tile_record;

        if ((record_index < 0) || !(dungeon_rooms[record_index].flags & ROOM_HOLY_BEAM)) {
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
    anim_table = killer_slot_f_default_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    sprite->frameTable = anim_table;
    select_sprite_entry(sprite,
        anim_table[VIEW_DIRECTION(actor->facing)],
        0);
}
