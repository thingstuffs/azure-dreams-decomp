#include "dungeon/monster/kewne.h"
#include "dungeon/monster/action_continuations.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/modules.h"
#include "dungeon/monster/hikewne.h"

#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/killer.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/killer_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Updates the entity action, facing direction, and animation from dungeon state. */
/* Selects Killer's movement, two attack modes, spells, and turn processing, then restores its directional
 * idle frames. */
void update_killer_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 *anim_table;
    s8 tile_record;
    u16 direction_aux;
    u32 dungeon_flags = g_dungeon_status.flags;

    if (dungeon_flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(actor, position, sprite, entity);
        return;
    }

    if (entity->mp == 0) {
        advance_actor_pending_action(actor, position, sprite, entity);
        if (sprite->frameTable != killer_frame_set_2) {
            sprite->frameTable = killer_frame_set;
            select_sprite_entry(sprite,
                killer_frame_set[VIEW_DIRECTION(entity->facing)],
                0);
        }
        return;
    }

    if (entity->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == killer_frame_set_2) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, killer_frame_set)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {

            anim_table = killer_direction_frames;
            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(entity->facing)],
                    0);
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, killer_hurt_direction_frames)) {
                return;
            }
        }

        if (entity->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, position, sprite, entity);
            update_killer_parent_motion(actor, position, sprite, entity);
            return;
        }

        if (can_entity_gain_level(entity) != 0) {
            process_selected_actor_record(actor, position, sprite, entity);
        }
    }

    tile_record = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_record;

    if (entity->pending_turn_updates > 0) {
        if (entity->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_block_move_slot_a(actor, position, sprite, entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (check_entity_relation(entity,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(actor, position, sprite, 0) == 0) {
                return;
            }
            entity->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
                choose_block_move_slot_a(actor, position, sprite, entity);
            return;
            }
        }

        switch (entity->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_SPECIAL:
            actor->action_state_flags |= 0x8000;
            /* fallthrough */
        case TURN_ACTION_ATTACK:
            if (entity->flags1C & ACTOR_PLAYER_SIDE) {
                if ((entity->action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_ATTACK) {
                    actor->action_state_flags &= 0x7FFF;
                }
            }
            if (validate_direction_and_initialize_action(actor, position, sprite, entity) == 0) {
                begin_killer_attack_action(actor, position, sprite, entity);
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
                entity->facing = direction;
                if (global_actor->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(actor, position, sprite, killer_spell_direction_frames, killer_action_resume_address);
                    return;
                }
            }
            /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(entity);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, sprite, killer_spell_direction_frames, killer_action_resume_address);
            return;
        default:
            choose_block_move_slot_a(actor, position, sprite, entity);
            return;
        }
    } else if (!(entity->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 record_index = tile_record;

        if ((record_index < 0) || !(dungeon_rooms[record_index].flags & ROOM_HOLY_BEAM)) {
            if (!(entity->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x,
                        reference_tile_object.tile_y) != 0) {
                    entity->facing = get_rounded_facing_and_rounding_flag(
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
    anim_table = killer_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    sprite->frameTable = anim_table;
    select_sprite_entry(sprite,
        anim_table[VIEW_DIRECTION(entity->facing)],
        0);
}
