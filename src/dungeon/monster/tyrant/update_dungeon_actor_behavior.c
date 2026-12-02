#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "engine/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"
void choose_tyrant_move_direction(ActorRecord *move_work, ObjectPosition *entry_context, SpriteFrameState *position, ActorRecord *actor);
s32 try_begin_tyrant_attack(ActorRecord *action_state, ObjectPosition *action_id, SpriteFrameState *sprite, ActorRecord *actor);
extern void func_80173900(void *, void *, void *, void *);
extern void begin_tyrant_defeat(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);

extern s32 tyrant_action_resume_address;
extern u8 tyrant_direction_frames[];
extern u8 tyrant_hurt_direction_frames[];
extern u8 tyrant_spell_direction_frames[];
extern u8 tyrant_dormant_direction_frames[];
extern u8 tyrant_sleep_direction_frames[];


/* Updates a dungeon actor's behavior, facing, and animation from its current state. */
void update_dungeon_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *map_object_arg, ActorRecord *actor_state_arg) {
    u8 *anim_table;
    s32 tile_id;
    u16 distance;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & 0x1000) {
        actor_arg->action_id = 0xE;
        advance_stored_entity_path(actor_arg, context_arg, map_object_arg, actor_state_arg);
        return;
    }

    if (actor_state_arg->mp == 0) {
        u8 *inactive_anims;

        advance_actor_pending_action(actor_arg, context_arg, map_object_arg, actor_state_arg);
        if (map_object_arg->frameTable != tyrant_sleep_direction_frames) {
            inactive_anims = tyrant_dormant_direction_frames;
            (map_object_arg->frameTable) = inactive_anims;
            select_sprite_entry(map_object_arg,
                inactive_anims[((g_game_work.view.camera_rotation.parts.viewAngle + actor_state_arg->facing + 0x100)
                    >> 9) & 7],
                0);
        }
        actor_arg->unk_AC.halves.high.s = 0;
        clear_slots_of_type(actor_state_arg, 0x1A);
        return;
    }

    if ((actor_state_arg->flags1C) & ACTOR_ASLEEP) {
        if (map_object_arg->frameTable == tyrant_sleep_direction_frames) {
            actor_arg->action_id = 0xD;
            actor_arg->action_phase = 1;
            actor_arg->unk_8C.word = 0;
            actor_state_arg->flags1C &= ~0x40000;
            return;
        }
        if (reset_actor_action_state(actor_arg, context_arg, map_object_arg, tyrant_dormant_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((actor_state_arg->flags1C) & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
        }

        if (actor_arg->action_id != 0xE) {
            u8 next_state = 0xE;

            anim_table = tyrant_direction_frames;
            if (map_object_arg->frameTable != anim_table) {
                (map_object_arg->frameTable) = anim_table;
                select_sprite_entry(map_object_arg,
                    anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor_state_arg->facing + 0x100)
                        >> 9) & 7],
                    0);
            }
            actor_arg->action_id = next_state;
        }

        actor_arg->action_state_flags &= 0xFFF3;
        if (actor_state_arg->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor_arg, context_arg, map_object_arg, tyrant_hurt_direction_frames)) {
                return;
            }
        }

        if ((actor_state_arg->flags1C) & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor_arg, context_arg, map_object_arg, actor_state_arg);
            func_80173900(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
        }

        if ((s16)can_entity_gain_level(actor_state_arg) != 0) {
            process_selected_actor_record(actor_arg, context_arg, map_object_arg, actor_state_arg);
        }
    }

    tile_id = find_active_rect_containing_point(map_object_arg->tile_x,
        map_object_arg->tile_y);
    map_object_arg->room_index = tile_id;

    if (actor_state_arg->pending_turn_updates > 0) {
        if ((actor_state_arg->flags1C) & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor_state_arg);
            return;
        }
        if ((map_object_arg->tile_x == reference_tile_object.tile_position.parts.tile_x && map_object_arg->tile_y == reference_tile_object.tile_position.parts.tile_y)) {
            choose_tyrant_move_direction(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
        }
        if (!(actor_state_arg->action_flags & 0x8000)) {
            if (g_dungeon_status.flags & 0x2000) {
                {
                    ObjectNodeHeader *previous_node;
                    void *previous_body;
                    ActorRecord *previous_actor;

                    previous_node = primary_actor_record->previous_actor_header;
                    previous_body = NODE_BODY(previous_node);
                    previous_actor = previous_body;
                    if ((s16)check_entity_relation(actor_state_arg,
                            previous_actor) != 0) {
                        return;
                    }
                }
            }
            if ((s16)relink_hikewne_path(actor_arg, context_arg, map_object_arg, 0) == 0) {
                return;
            }
            actor_state_arg->action_flags |= 0x4000;
            if (!(actor_state_arg->action_flags & 0x8000)) {
                choose_tyrant_move_direction(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
            }
        }

        switch (actor_state_arg->action_flags & 0x3FFF) {
        case 8:
            if ((s16)try_begin_tyrant_attack(actor_arg, context_arg, map_object_arg, actor_state_arg) == 0) {
                begin_dragon_attack(actor_arg, context_arg, map_object_arg, actor_state_arg);
                return;
            }
            return;
        case 9:
            begin_tyrant_defeat(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
        case 5:
        case 6:
        case 7:
            {
                ActorRecord *player;
                s32 direction;

                direction = get_rounded_facing_and_rounding_flag(
                    map_object_arg->tile_x, map_object_arg->tile_y,
                    reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                    &distance);
                player = primary_actor_record;
                actor_state_arg->facing = direction;
                if (player->action_id == 0x11) {
                    begin_actor_spell_action(actor_arg, context_arg, map_object_arg, tyrant_spell_direction_frames, &tyrant_action_resume_address);
                    return;
                }
            }
            /* fallthrough */
        case 12:
            update_actor_status_and_mp(actor_state_arg);
            return;
        case 1:
        case 2:
        case 3:
            begin_actor_spell_action(actor_arg, context_arg, map_object_arg, tyrant_spell_direction_frames, &tyrant_action_resume_address);
            return;
        default:
            choose_tyrant_move_direction(actor_arg, context_arg, map_object_arg, actor_state_arg);
            return;
        }
    } else if (!((actor_state_arg->flags1C) & ACTOR_PLAYER_SIDE)) {
        s32 record_index = (s8)tile_id;

        if ((record_index < 0) || !(dungeon_rooms[record_index].flags & 2)) {
            if (!((actor_state_arg->flags1C) & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if ((s16)test_neighbor_position_relation(map_object_arg->tile_x,
                        map_object_arg->tile_y, reference_tile_object.tile_position.parts.tile_x,
                        reference_tile_object.tile_position.parts.tile_y) != 0) {
                    actor_state_arg->facing = get_rounded_facing_and_rounding_flag(
                        map_object_arg->tile_x,
                            map_object_arg->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                        &distance);
                }
            }
        }
    }

    if (g_dungeon_status.flags & 0x2000) {
        return;
    }
    if (map_object_arg->flags & 0x40) {
        return;
    }
    anim_table = tyrant_direction_frames;
    if (map_object_arg->frameTable == anim_table) {
        return;
    }
    (map_object_arg->frameTable) = anim_table;
    select_sprite_entry(map_object_arg,
        ((((g_game_work.view.camera_rotation.parts.viewAngle + actor_state_arg->facing + 0x100) >> 9) & 7) + anim_table)[0],
        0);
}
