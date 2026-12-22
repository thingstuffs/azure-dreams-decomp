#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/state.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/effect/sprite/beldo_pulse_data.h"
#include "shared/actor_action_flags.h"



/* Interprets timed direction commands, relative script jumps, and form changes while updating actor status
 * and MP. */
s32 run_beldo_large_action_script(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 angle_out[2];
    ActorRecord *actor;
    EncounterScriptStep *script;
    s32 command;
    s32 command_byte;
    s32 animation;
    s32 next_phase;
    s32 opcode;
    long sequence_index;
    u8 *frame;
    void **frame_slot;
    u8 *sequence;
    u8 *start_sequence;
    u8 *old_sequence;
    EncounterScriptStep *jump_script;
    u8 duration;
    s32 state;
    u16 timer;
    s32 event_state;
    u16 old_flags;

    actor = entity;
top:
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return 0;
    }
    script = encounter_script_cursor;
    command = script->command;
    command_byte = (u8) command;
    if (command_byte == 0) {
        /* Clear the active flag set at script startup. */
        entity->tail.scratch.beldo_large.script_active = 0;
    } else {
        duration = script->ticks;
        timer = (u16)(beldo_script_timer + 1);
        beldo_script_timer = (s16)timer;
        if (duration < (s16)timer) {
            encounter_script_cursor = script + 1;
            beldo_script_timer = 0;
        }
        old_flags = actor->action_flags;
        actor->facing = (command & 7) << 9;
        actor->action_flags = old_flags | ACTOR_ACTION_PENDING;
        opcode = command_byte & 0xF8;
        switch (opcode) {
        case 0xD0:
            jump_script = encounter_script_cursor;
            beldo_script_timer = 0;
            jump_script += jump_script->ticks;
            encounter_script_cursor = jump_script;
            goto top;

        case 0x08:
            advance_actor_movement_step(entity, position, sprite, actor);
            return 0;

        case 0xF0:
            start_actor_directional_action(entity, position, sprite, actor);
            return 0;

        case 0xE8:
            actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
            complete_actor_facing_action(entity, position, sprite, actor);
            return 0;

        case 0x10:
            animation = entity->tail.scratch.beldo_large.pose;
            switch (animation) {
            case BELDO_FORM_FIRST:
                old_sequence = sprite->frameTable;
                sequence = beldo_large_frame_set_2;
                break;
            case BELDO_FORM_UNUSED:
                old_sequence = sprite->frameTable;
                sequence = beldo_large_frame_set_5;
                break;
            case BELDO_FORM_SECOND:
                old_sequence = sprite->frameTable;
                sequence = beldo_large_frame_set_1;
                break;
            case BELDO_FORM_THIRD:
                old_sequence = sprite->frameTable;
                sequence = beldo_large_frame_set_3;
                break;
            default:
                update_actor_status_and_mp(actor);
                return 0;
            }

            if (old_sequence == sequence) {
                break;
            }
            frame_slot = &sprite->frameTable;
            *frame_slot = sequence;
            sequence_index = VIEW_DIRECTION(actor->facing);
            sequence_index += (long)sequence;
            select_sprite_entry(sprite, *(u8 *)sequence_index, 0);
            break;

        case 0xF8:
            state = entity->action_phase;
            switch (state) {
            case 0:
            {
                s16 *angle_base;

                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_FIRST) {
                    break;
                }
                old_sequence = sprite->frameTable;
                start_sequence = beldo_initial_transform_direction_frames;
                if (old_sequence == start_sequence) {
                    break;
                }
                angle_base = &g_game_work.view.camera_rotation.parts.viewAngle;
                frame_slot = &sprite->frameTable;
                *frame_slot = start_sequence;
                sequence_index = ((*angle_base + actor->facing + 0x100) >> 9) & 7;
                frame = sequence_index + start_sequence;
                select_sprite_entry(sprite, *frame, sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            }
            case 1:
            {
                s16 *angle_base;

                entity->action_timer++;
                if ((s16)entity->action_timer < 0x28) {
                    break;
                }
                entity->tail.scratch.beldo_large.pose = BELDO_FORM_SECOND;
                angle_base = &g_game_work.view.camera_rotation.parts.viewAngle;
                frame_slot = &sprite->frameTable;
                sequence = (*frame_slot = beldo_large_frame_set_1);
                sequence_index = ((*angle_base + actor->facing + 0x100) >> 9) & 7;
                frame = sequence_index + sequence;
                select_sprite_entry(sprite, *frame, 0);
                entity->action_phase++;
                break;
            }
            }
            break;

        case 0xE0:
            event_state = entity->action_phase;
            switch (event_state) {
            case 0:
            {
                s16 *angle_base;
                u8 *event_sequence;

                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_SECOND) {
                    break;
                }
                event_sequence = beldo_final_transform_direction_frames;
                if (sprite->frameTable == event_sequence) {
                    break;
                }
                angle_base = &g_game_work.view.camera_rotation.parts.viewAngle;
                frame_slot = &sprite->frameTable;
                *frame_slot = event_sequence;
                sequence_index = ((*angle_base + actor->facing + 0x100) >> 9) & 7;
                frame = sequence_index + event_sequence;
                select_sprite_entry(sprite, *frame, sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            }
            case 1:
            {
                s16 *angle_base;

                entity->action_timer++;
                if ((s16)entity->action_timer == 0x1A) {
                    advance_secondary_object_state();
                    advance_multi_form_ring_phase();
                    beldo_pulse_fade_trigger = event_state;
                    func_80170838();
                }
                if (entity->action_timer == 0x24) {
                    play_sound_if_enabled(0x819);
                }
                if (entity->action_timer < 0x2C) {
                    break;
                }
                entity->tail.scratch.beldo_large.pose = BELDO_FORM_THIRD;
                angle_base = &g_game_work.view.camera_rotation.parts.viewAngle;
                frame_slot = &sprite->frameTable;
                sequence = (*frame_slot = beldo_large_frame_set_3);
                sequence_index = ((*angle_base + actor->facing + 0x100) >> 9) & 7;
                select_sprite_entry(sprite, sequence[(u16)sequence_index], 0);
                entity->action_phase++;
                break;
            }
            }
            break;

        case 0xD8:
            state = entity->action_phase;
            next_phase = 1;
            switch (state) {
            case 0:
                entity->action_phase = next_phase;
                entity->action_timer = 0;
                entity->tail.scratch.beldo_large.shake_step = 0;
            /* fallthrough */
            case 1:
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
                entity->action_timer++;
                if ((s16)entity->action_timer & 1) {
                    entity->tail.scratch.beldo_large.shake_step = -1;
                } else {
                    entity->tail.scratch.beldo_large.shake_step = 1;
                }
                break;
            }
            break;

        case 0xC8:
            state = entity->action_phase;
            switch (state) {
            case 0:
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
                entity->action_phase++;
                entity->action_timer = 0;
                entity->tail.scratch.beldo_large.shake_step = 0;
                /* Advance the form transition from phase 1. */
                entity->tail.scratch.beldo_large.state = 2;
                break;
            case 1:
            {
                s16 *angle_base;
                u8 *idle_sequence;

                entity->action_timer++;
                if ((s16)entity->action_timer >= 4) {
                    entity->action_timer = 0;
                    entity->action_phase++;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
                    idle_sequence = beldo_large_frame_set_2;
                    angle_base = &g_game_work.view.camera_rotation.parts.viewAngle;
                    entity->tail.scratch.beldo_large.pose = BELDO_FORM_FIRST;
                    frame_slot = &sprite->frameTable;
                    *frame_slot = idle_sequence;
                    sequence_index = ((*angle_base + actor->facing + 0x100) >> 9) & 7;
                    select_sprite_entry(sprite, idle_sequence[(u16)sequence_index], 0);
                }
            }
            /* fallthrough */
            case 2:
                actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
                break;
            }
            break;
        }
    }

    update_actor_status_and_mp(actor);
    return 0;
}
