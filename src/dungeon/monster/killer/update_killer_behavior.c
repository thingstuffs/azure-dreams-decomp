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
extern void update_killer_parent_motion(void *, void *, void *, void *);

extern u8 killer_action_resume_address;
#include "dungeon/monster/killer.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/killer_frames.h"

extern u8 killer_hurt_direction_frames[];
extern u8 killer_spell_direction_frames[];

/* Updates the entity action, facing direction, and animation from dungeon state. */
/* Selects Killer's movement, two attack modes, spells, and turn processing, then restores its directional
 * idle frames. */
void update_killer_behavior(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 *anim_table;
    s32 tile_record;
    u16 direction_aux;
    u32 dungeon_flags = g_dungeon_status.flags;

    if (dungeon_flags & 0x1000) {
        actor->action_id = 0xE;
        advance_grineut_stored_path(actor, context, sprite, entity);
        return;
    }

    if (entity->mp == 0) {
        advance_actor_pending_action(actor, context, sprite, entity);
        if (sprite->frameTable != killer_frame_set_2) {
            (sprite->frameTable) = killer_frame_set;
            select_sprite_entry(sprite,
                killer_frame_set[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
        }
        return;
    }

    if ((entity->flags1C) & ACTOR_ASLEEP) {
        if (sprite->frameTable == killer_frame_set_2) {
            actor->action_id = 0xD;
            actor->action_phase = 1;
            actor->unk_8C.word = 0;
            entity->flags1C &= ~0x40000;
            return;
        }
        if (reset_actor_action_state(actor, context, sprite, killer_frame_set)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((entity->flags1C) & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, context, sprite, entity);
            return;
        }

        if (actor->action_id != 0xE) {
            u8 next_state = 0xE;

            anim_table = killer_direction_frames;
            if (sprite->frameTable != anim_table) {
                (sprite->frameTable) = anim_table;
                select_sprite_entry(sprite,
                    anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                    0);
            }
            actor->action_id = next_state;
        }

        actor->action_state_flags &= 0xFFF3;
        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, context, sprite, killer_hurt_direction_frames)) {
                return;
            }
        }

        if ((entity->flags1C) & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, context, sprite, entity);
            update_killer_parent_motion(actor, context, sprite, entity);
            return;
        }

        if ((s16)can_entity_gain_level(entity) != 0) {
            process_selected_actor_record(actor, context, sprite, entity);
        }
    }

    tile_record = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_record;

    if (entity->pending_turn_updates > 0) {
        if ((entity->flags1C) & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_position.parts.tile_x && sprite->tile_y == reference_tile_object.tile_position.parts.tile_y)) {
            choose_block_move_slot_a(actor, context, sprite, entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & 0x2000) {
                {
                    ObjectNodeHeader *previous_node;
                    void *previous_body;
                    ActorRecord *previous_actor;

                    previous_node = primary_actor_record->previous_actor_header;
                    previous_body = NODE_BODY(previous_node);
                    previous_actor = previous_body;
                    if ((s16)check_entity_relation(entity,
                            previous_actor) != 0) {
                        return;
                    }
                }
            }
            if ((s16)relink_hikewne_path(actor, context, sprite, 0) == 0) {
                return;
            }
            entity->action_flags |= 0x4000;
            if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
                choose_block_move_slot_a(actor, context, sprite, entity);
            return;
            }
        }

        switch (entity->action_flags & ACTOR_ACTION_CODE_MASK) {
        case 9:
            actor->action_state_flags |= 0x8000;
            /* fallthrough */
        case 8:
            if ((entity->flags1C) & ACTOR_PLAYER_SIDE) {
                if ((entity->action_flags & ACTOR_ACTION_CODE_MASK) == 8) {
                    actor->action_state_flags &= 0x7FFF;
                }
            }
            if ((s16)validate_direction_and_initialize_action(actor, context, sprite, entity) == 0) {
                begin_killer_attack_action(actor, context, sprite, entity);
                return;
            }
            return;
        case 5:
        case 6:
        case 7:
            {
                ActorRecord *global_actor;
                s32 direction;

                direction = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                    &direction_aux);
                global_actor = primary_actor_record;
                entity->facing = direction;
                if (global_actor->action_id == 0x11) {
                    begin_actor_spell_action(actor, context, sprite, killer_spell_direction_frames, &killer_action_resume_address);
                    return;
                }
            }
            /* fallthrough */
        case 12:
            update_actor_status_and_mp(entity);
            return;
        case 1:
        case 2:
        case 3:
            begin_actor_spell_action(actor, context, sprite, killer_spell_direction_frames, &killer_action_resume_address);
            return;
        default:
            choose_block_move_slot_a(actor, context, sprite, entity);
            return;
        }
    } else if (!((entity->flags1C) & ACTOR_PLAYER_SIDE)) {
        s32 record_index = (s8)tile_record;

        if ((record_index < 0) || !(dungeon_rooms[record_index].flags & 2)) {
            if (!((entity->flags1C) & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if ((s16)test_neighbor_position_relation(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_position.parts.tile_x,
                        reference_tile_object.tile_position.parts.tile_y) != 0) {
                    entity->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                        &direction_aux);
                }
            }
        }
    }

    if (g_dungeon_status.flags & 0x2000) {
        return;
    }
    if (sprite->flags & 0x40) {
        return;
    }
    anim_table = killer_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    (sprite->frameTable) = anim_table;
    select_sprite_entry(sprite,
        *(u8 *)((((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7) + (u32)anim_table),
        0);
}
