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
    u8 command;
    s32 command_byte;
    s32 next_phase;
    s32 opcode;
    EncounterScriptStep *jump_script;
    u8 duration;
    s32 state;
    s16 timer;
    s32 event_state;
    u16 old_flags;

    actor = entity;
top:
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return 0;
    }
    script = encounter_script_cursor;
    command = script->command;
    command_byte = command;
    if (command_byte == 0) {
        /* Clear the active flag set at script startup. */
        entity->tail.scratch.beldo_large.script_active = 0;
    } else {
        duration = script->ticks;
        timer = beldo_script_timer + 1;
        beldo_script_timer = timer;
        if (duration < timer) {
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
            switch (entity->tail.scratch.beldo_large.pose) {
            case BELDO_FORM_FIRST:
                if (sprite->frameTable != beldo_large_frame_set_2) {
                    sprite->frameTable = beldo_large_frame_set_2;
                    select_sprite_entry(sprite, beldo_large_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
                }
                break;
            case BELDO_FORM_UNUSED:
                if (sprite->frameTable != beldo_large_frame_set_5) {
                    sprite->frameTable = beldo_large_frame_set_5;
                    select_sprite_entry(sprite, beldo_large_frame_set_5[VIEW_DIRECTION(actor->facing)], 0);
                }
                break;
            case BELDO_FORM_SECOND:
                if (sprite->frameTable != beldo_large_frame_set_1) {
                    sprite->frameTable = beldo_large_frame_set_1;
                    select_sprite_entry(sprite, beldo_large_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
                }
                break;
            case BELDO_FORM_THIRD:
                if (sprite->frameTable != beldo_large_frame_set_3) {
                    sprite->frameTable = beldo_large_frame_set_3;
                    select_sprite_entry(sprite, beldo_large_frame_set_3[VIEW_DIRECTION(actor->facing)], 0);
                }
                break;
            default:
                update_actor_status_and_mp(actor);
                return 0;
            }
            break;

        case 0xF8:
            state = entity->action_phase;
            switch (state) {
            case 0:
            {
                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_FIRST) {
                    break;
                }
                if (sprite->frameTable == beldo_initial_transform_direction_frames) {
                    break;
                }
                sprite->frameTable = beldo_initial_transform_direction_frames;
                select_sprite_entry(sprite, beldo_initial_transform_direction_frames[VIEW_DIRECTION(actor->facing)], sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            }
            case 1:
            {
                entity->action_timer++;
                if (entity->action_timer < 0x28) {
                    break;
                }
                entity->tail.scratch.beldo_large.pose = BELDO_FORM_SECOND;
                sprite->frameTable = beldo_large_frame_set_1;
                select_sprite_entry(sprite, beldo_large_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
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
                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_SECOND) {
                    break;
                }
                if (sprite->frameTable == beldo_final_transform_direction_frames) {
                    break;
                }
                sprite->frameTable = beldo_final_transform_direction_frames;
                select_sprite_entry(sprite, beldo_final_transform_direction_frames[VIEW_DIRECTION(actor->facing)], sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            }
            case 1:
            {
                entity->action_timer++;
                if (entity->action_timer == 0x1A) {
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
                sprite->frameTable = beldo_large_frame_set_3;
                select_sprite_entry(sprite, beldo_large_frame_set_3[VIEW_DIRECTION(actor->facing)], 0);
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
                if (entity->action_timer & 1) {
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
                entity->action_timer++;
                if (entity->action_timer >= 4) {
                    entity->action_timer = 0;
                    entity->action_phase++;
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, angle_out);
                    entity->tail.scratch.beldo_large.pose = BELDO_FORM_FIRST;
                    sprite->frameTable = beldo_large_frame_set_2;
                    select_sprite_entry(sprite, beldo_large_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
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
