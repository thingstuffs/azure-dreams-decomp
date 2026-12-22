#include "dungeon/monster/kewne.h"
#include "shared/sprite_part_command.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "engine/node/allocation.h"
#include "sdk/libgpu.h"



extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/mandara_frames.h"

#include "dungeon/actor/state.h"

/* Advances the actor action through its entry, active, and exit animation states. */
/* Animates entry and exit palette changes for status slot 1, processes turns while active, and restores
 * the callback. */
void advance_actor_entry_active_exit_states(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 record_index;
    MandaraEntryEffectBody *effect_state;

    switch (body->action_phase) {
    case 0:
    {
        s32 index_twice;
        s32 word_offset;
        SpritePartCommand *facing_record;
        SpritePartCommand *record;
        u8 *direction_table;
        ObjectNodeHeader *effect;
        u16 facing;

        record_index = 0;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        body->tail.scratch.mandara.palette = sprite->clut;
        record = sprite->source;
        while (1) {
            index_twice = record_index << 1;
            if (!(record->flags & 0x20)) {
                break;
            }
            record++;
            record_index++;
        }
        word_offset = index_twice + record_index;
        facing_record = (SpritePartCommand *)((unsigned long)(word_offset << 2) +
                       (unsigned long)sprite->source);
        body->tail.scratch.mandara.angle =
            facing_record->clut & 0xFFC0;

        direction_table = mandara_frame_set_1;
        sprite->frameTable = direction_table;
        select_sprite_entry(
            sprite,
            direction_table[VIEW_DIRECTION(actor->facing)],
            0);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        effect = allocate_list_node(0x10, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != 0) {
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            facing = body->tail.scratch.mandara.angle;
            effect_state->source_rect.w = 0x100;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = (s16)facing >> 6;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->mode = 0;
        }
        body->action_phase++;
        return;
    }

    case 1:
    {
        s32 angle_shifted;
        s32 signed_angle;
        s32 rounded_angle;
        s32 angle_remainder;
        u16 timer;

        angle_shifted = (unsigned short)body->tail.scratch.mandara.palette << 16;
        signed_angle = angle_shifted >> 16;
        rounded_angle = signed_angle;
        angle_remainder = signed_angle - ((rounded_angle / 8) << 3);
        sprite->clut =
            GetClut(
                ((((s16)angle_remainder >> 2) << 6) + 0x340),
                ((angle_shifted >> 19) + 0x100)) -
            body->tail.scratch.mandara.angle;

        timer = --body->action_timer;
        if ((s16)timer > 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        sprite->clut = body->tail.scratch.mandara.palette - 0x40;
        body->action_phase++;
        return;
    }

    case 2:
    {
        u32 actor_flags;
        s32 index_twice;
        s32 word_offset;
        SpritePartCommand *facing_record;
        SpritePartCommand *record;
        u8 *direction_table;
        u8 *exit_table;
        ObjectNodeHeader *effect;
        void *check_actor;
        u16 facing;

        if (body->tail.scratch.mandara.angle == 0) {
            record_index = 0;
            record = sprite->source;
            while (1) {
                index_twice = record_index << 1;
                if (!(record->flags & 0x20)) {
                    break;
                }
                record++;
                record_index++;
            }
            word_offset = index_twice + record_index;
            facing_record = (SpritePartCommand *)((unsigned long)(word_offset << 2) +
                           (unsigned long)sprite->source);
            body->tail.scratch.mandara.angle =
                facing_record->clut & 0xFFC0;
        }

        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            direction_table = mandara_frame_set_1;
            sprite->frameTable = direction_table;
            select_sprite_entry(
                sprite,
                direction_table[VIEW_DIRECTION(actor->facing)],
                0);

            effect = allocate_list_node(0x10, &scene_object_list_anchor.next);
            effect_state = NODE_BODY(effect);
            if (effect != 0) {
                effect->update_callback = mandara_object_callback;
                effect_state->source_rect.x = 0;
                facing = body->tail.scratch.mandara.angle;
                effect_state->source_rect.w = 0x100;
                effect_state->source_rect.h = 1;
                effect_state->duration = 8;
                effect_state->source_rect.y = (s16)facing >> 6;
                body->action_timer = 8;
                effect_state->frame = 0;
                effect_state->mode = 1;
            }

            body->tail.scratch.mandara.palette = sprite->clut + 0x40;
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            body->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & 0x1000) {
            return;
        }
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                return;
            }
        }

        if (actor->mp == 0) {
            if (g_dungeon_status.flags & 0x2008) {
                return;
            }
            advance_actor_pending_action(body, position, sprite, actor);
            return;
        }

        if ((s16)has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            func_80174250(body, position, sprite, actor);
            return;
        }

        if (actor->pending_turn_updates == 0) {
            return;
        }
        if ((s16)has_pending_actor_or_turn_action(actor) != 0) {
            if ((s16)check_entity_relation(
                    actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            s8 tile;

            check_actor = &reference_tile_object;
            tile = sprite->room_index;
            if ((tile != reference_tile_object.room_index) || (tile < 0)) {
                s32 distance;

                distance = (s16)get_tile_chebyshev_distance(&reference_tile_object, sprite);
                check_actor = actor;
                if (distance >= 2) {
                    goto second_call;
                }
            }
            if (!(generate_random_value() & 7)) {
                clear_slots_of_type(actor, STATUS_SLEEP);
            }
        }

        check_actor = actor;
second_call:
        if ((s16)get_entity_effect_value(check_actor, STATUS_SLEEP) != 0) {
            return;
        }

        exit_table = mandara_frame_set_1;
        sprite->frameTable = exit_table;
        select_sprite_entry(
            sprite,
            exit_table[VIEW_DIRECTION(actor->facing)],
            0);

        effect = allocate_list_node(0x10, &scene_object_list_anchor.next);
        effect_state = NODE_BODY(effect);
        if (effect != 0) {
            u16 angle;
            effect->update_callback = mandara_object_callback;
            effect_state->source_rect.x = 0;
            angle = body->tail.scratch.mandara.angle;
            effect_state->source_rect.w = 0x100;
            effect_state->source_rect.h = 1;
            effect_state->duration = 8;
            effect_state->source_rect.y = (s16)angle >> 6;
            body->action_timer = 8;
            effect_state->frame = 0;
            effect_state->mode = 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        body->tail.scratch.mandara.palette = sprite->clut + 0x40;
        return;
    }

    case 3:
    {
        s32 angle_shifted;
        s32 signed_angle;
        s32 rounded_angle;
        s32 angle_remainder;
        u16 timer;

        angle_shifted = (unsigned short)body->tail.scratch.mandara.palette << 16;
        signed_angle = angle_shifted >> 16;
        angle_remainder = signed_angle - ((signed_angle / 8) << 3);
        sprite->clut =
            GetClut(
                ((((s16)angle_remainder >> 2) << 6) + 0x340),
                ((angle_shifted >> 19) + 0x102)) -
            body->tail.scratch.mandara.angle;

        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer--;
            if ((s16)body->action_timer > 0) {
                return;
            }
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->flags1C &= ~ACTOR_ASLEEP;
        body->action_callback.address = mandara_action_resume_address;
        sprite->clut = body->tail.scratch.mandara.palette;
    }
    }

}
