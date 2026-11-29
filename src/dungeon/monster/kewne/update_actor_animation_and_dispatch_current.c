#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/player/object.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
extern void func_8015F854(ActorRecord *move_data, ObjectPosition *context, SpriteFrameState *position_data, ActorRecord *actor_data);
s32 func_8015FF9C(ActorRecord *action_state, ObjectPosition *action_param, SpriteFrameState *visual_data, ActorRecord *actor);
extern void func_80160234(ActorRecord *controller, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
extern void func_80160358(void *, void *, void *, void *);
extern s32 func_8016066C(void *, void *, void *, s32);
extern void func_80162574(void *, ObjectPosition *, void *, ActorRecord *);

extern u8 kewne_slot_d_idle_direction_frames[];
extern u8 kewne_slot_d_hurt_direction_frames[];
extern u8 kewne_slot_d_spell_direction_frames[];
extern u8 kewne_slot_d_sleep_direction_frames[];
extern u8 D_80163EB0[];
extern u8 kewne_slot_d_turn_direction_frames[];

/* Update a dungeon actor's animation and dispatch its current behavior. */
void update_actor_animation_and_dispatch_current(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 distance;
    s8 room_id;
    u16 action_flags;

    if (g_dungeon_status.flags & 0x1000) {
        actor->action_id = 0xE;
        advance_actor_path_and_facing(actor, context, sprite, entity);
        return;
    }

    if (entity->mp == 0) {
        u8 *anim_table;

        advance_actor_pending_action(actor, context, sprite, entity);
        if (sprite->frameTable == kewne_slot_d_sleep_direction_frames) {
            return;
        }
        anim_table = D_80163EB0;
        (sprite->frameTable) = anim_table;
        select_sprite_entry(sprite,
            anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
            0);
        return;
    }

    if ((entity->flags1C) & ACTOR_ASLEEP) {
        if (sprite->frameTable == kewne_slot_d_sleep_direction_frames) {
            actor->action_id = 0xD;
            actor->action_phase = 1;
            actor->unk_8C.word = 0;
            entity->flags1C &= ~0x40000;
            return;
        }
        if (reset_actor_action_state(actor, context, sprite, D_80163EB0) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((entity->flags1C) & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, context, sprite, entity);
            return;
        }

        {
            void *current_anim;
            u8 *anim_table;

            if (actor->action_id != 0xE) {
                actor->action_id = 0xE;
                actor->unk_B0.halves.high.s = 0;
            }

            current_anim = sprite->frameTable;
            if (current_anim == kewne_slot_d_turn_direction_frames) {
                if (sprite->flags & 0xE000) {
                    u8 *reset_anim = kewne_slot_d_idle_direction_frames;

                    (sprite->frameTable) = reset_anim;
                    select_sprite_entry(sprite,
                        reset_anim[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                        0);
                    sprite->frame_ticks = 1;
                    actor->unk_A0.parts.high = 0;
                    actor->unk_9E = 0;
                }
            } else {
                anim_table = kewne_slot_d_idle_direction_frames;
                if (current_anim != anim_table) {
                    (sprite->frameTable) = anim_table;
                    select_sprite_entry(sprite,
                        anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                        0);
                    sprite->frame_ticks = 1;
                    actor->unk_A0.parts.high = 0;
                    actor->unk_9E = 0;
                }
            }
        }

        entity->flags1C |= 0x40000;
        actor->action_state_flags &= 0xFFF7;

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, context, sprite, kewne_slot_d_hurt_direction_frames) != 0) {
                return;
            }
        }

        if ((entity->flags1C) & ACTOR_LIFTED) {
            s16 adjusted_offset;

            begin_actor_move_to_target_facing(actor, context, sprite, entity);
            adjusted_offset = actor->unk_90.parts.high - actor->unk_A0.parts.high;
            actor->unk_A0.parts.high = 0;
            actor->unk_9E = 0;
            actor->unk_90.parts.high = adjusted_offset;
            func_80162574(actor, context, sprite, entity);
            return;
        }

        if ((can_entity_gain_level(entity) << 16) != 0) {
            process_selected_actor_record(actor, context, sprite, entity);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (entity->pending_turn_updates > 0) {
        if ((entity->flags1C) & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if (sprite->tile_x == reference_tile_object.tile_position.parts.tile_x &&
            sprite->tile_y == reference_tile_object.tile_position.parts.tile_y) {
            func_8015F854(actor, context, sprite, entity);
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
                    if ((check_entity_relation(entity,
                            previous_actor) << 16) != 0) {
                        return;
                    }
                }
            }
            if ((func_8016066C(actor, context, sprite, 0) << 16) == 0) {
                return;
            }
            action_flags = entity->action_flags | 0x4000;
            entity->action_flags = action_flags;
            if (!(action_flags & 0x8000)) {
                func_8015F854(actor, context, sprite, entity);
            return;
            }
        }

        {
            u32 action_index = (u32)((entity->action_flags & ACTOR_ACTION_CODE_MASK) - 1);

            switch (action_index) {
            case 7:
            case 8:
                if ((func_8015FF9C(actor, context, sprite, entity) << 16) != 0) {
                    return;
                }
                func_80160234(actor, context, sprite, entity);
                return;

            case 4:
            case 5:
            case 6:
            {
                ActorRecord *player;
                s16 facing_angle;

                facing_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                    &distance);
                player = primary_actor_record;
                entity->facing = facing_angle;
                if (player->action_id == 0x11) {
                    begin_actor_spell_action(actor, context, sprite, kewne_slot_d_spell_direction_frames, update_actor_animation_and_dispatch_current);
                    return;
                }
            }
                                            /* fallthrough */

            case 11:
                update_actor_status_and_mp(entity);
                return;

            case 0:
            case 1:
            case 2:
                begin_actor_spell_action(actor, context, sprite, kewne_slot_d_spell_direction_frames, update_actor_animation_and_dispatch_current);
                return;

            case 3:
            case 9:
            case 10:
            default:
                func_8015F854(actor, context, sprite, entity);
                return;
            }
        }
    }

    if (!((entity->flags1C) & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & 2)) {
            if (!((entity->flags1C) & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if ((test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y) << 16) != 0) {
                    entity->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y,
                        &distance);
                    return;
                }
            }
        }
    } else if ((get_entity_effect_value(entity, STATUS_PARALYSIS) << 16) == 0) {
        if (primary_actor_record->action_id == 0x17) {
            func_80160358(actor, context, sprite, entity);
        }
    }
}
