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
#include "shared/audio_commands.h"

enum {
    BELDO_CHANGE_START = 0,
    BELDO_CHANGE_WAIT = 1,
    BELDO_CHANGE_FACE_PLAYER = 2
};
enum {
    BELDO_CMD_MOVE = 0x8,
    BELDO_CMD_IDLE_FRAMES = 0x10,
    BELDO_CMD_TO_FIRST = 0xC8,
    BELDO_CMD_JUMP_RELATIVE = 0xD0,
    BELDO_CMD_SHAKE = 0xD8,
    BELDO_CMD_TO_THIRD = 0xE0,
    BELDO_CMD_TARGET_RIBBONS = 0xE8,
    BELDO_CMD_RIBBON_KNOCK_BACK = 0xF0,
    BELDO_CMD_TO_SECOND = 0xF8
};
#define BELDO_CMD_OPCODE_MASK 0xF8

/* ActorRecord.action_phase tracks the shake command in Beldo's encounter script. */
enum BeldoShakePhase {
    BELDO_SHAKE_BEGIN = 0, /* Clear the shake offset and timer and enter the shaking phase immediately */
    BELDO_SHAKE_FACE_PLAYER = 1, /* Face the player and alternate the vertical offset on successive ticks */
};

/* Runs one step of Beldo's scripted scene from timed commands: turns, moves, actions, script jumps and changes of
 * form. */
s32 run_beldo_large_action_script(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 facing_flags[4];
    ActorRecord *actor;
    EncounterScriptStep *script;
    u8 command;
    s32 command_byte;
    s32 opcode;
    EncounterScriptStep *jump_script;
    u8 repeat_limit;
    s32 action_phase;
    s32 final_transform_phase;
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
        repeat_limit = script->ticks;
        beldo_script_timer++;
        if (repeat_limit < beldo_script_timer) {
            encounter_script_cursor = script + 1;
            beldo_script_timer = 0;
        }
        old_flags = actor->creature.action_flags;
        actor->creature.facing = (command & DIRECTION_MASK) << DIRECTION_SHIFT;
        actor->creature.action_flags = old_flags | ACTOR_ACTION_PENDING;
        opcode = command_byte & BELDO_CMD_OPCODE_MASK;
        switch (opcode) {
        case BELDO_CMD_JUMP_RELATIVE:
            jump_script = encounter_script_cursor;
            beldo_script_timer = 0;
            jump_script += jump_script->ticks;
            encounter_script_cursor = jump_script;
            goto top;

        case BELDO_CMD_MOVE:
            advance_actor_movement_step(entity, position, sprite, actor);
            return 0;

        case BELDO_CMD_RIBBON_KNOCK_BACK:
            begin_large_beldo_ribbon_knockback(entity, position, sprite, actor);
            return 0;

        case BELDO_CMD_TARGET_RIBBONS:
            actor->creature.facing =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, facing_flags);
            begin_large_beldo_targeted_ribbons(entity, position, sprite, actor);
            return 0;

        case BELDO_CMD_IDLE_FRAMES:
            switch (entity->tail.scratch.beldo_large.pose) {
            case BELDO_FORM_FIRST:
                if (sprite->frameTable != beldo_initial_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
                }
                break;
            case BELDO_FORM_UNUSED:
                if (sprite->frameTable != beldo_variant_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, actor->creature.facing);
                }
                break;
            case BELDO_FORM_SECOND:
                if (sprite->frameTable != beldo_mid_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, actor->creature.facing);
                }
                break;
            case BELDO_FORM_THIRD:
                if (sprite->frameTable != beldo_final_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, actor->creature.facing);
                }
                break;
            default:
                update_actor_status_and_mp(actor);
                return 0;
            }
            break;

        case BELDO_CMD_TO_SECOND:
            action_phase = entity->action_phase;
            switch (action_phase) {
            case BELDO_CHANGE_START:
                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_FIRST) {
                    break;
                }
                if (sprite->frameTable == beldo_initial_transform_direction_frames) {
                    break;
                }
                sprite->frameTable = beldo_initial_transform_direction_frames;
                select_sprite_entry(sprite,
                                    beldo_initial_transform_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                    sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            case BELDO_CHANGE_WAIT:
                entity->action_timer++;
                if (entity->action_timer < 40) {
                    break;
                }
                entity->tail.scratch.beldo_large.pose = BELDO_FORM_SECOND;
                SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, actor->creature.facing);
                entity->action_phase++;
                break;
            }
            break;

        case BELDO_CMD_TO_THIRD:
            final_transform_phase = entity->action_phase;
            switch (final_transform_phase) {
            case BELDO_CHANGE_START:
                if (entity->tail.scratch.beldo_large.pose != BELDO_FORM_SECOND) {
                    break;
                }
                if (sprite->frameTable == beldo_final_transform_direction_frames) {
                    break;
                }
                sprite->frameTable = beldo_final_transform_direction_frames;
                select_sprite_entry(sprite,
                                    beldo_final_transform_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                    sprite->frame_index);
                entity->action_phase++;
                entity->action_timer = 0;
                break;
            case BELDO_CHANGE_WAIT:
                entity->action_timer++;
                if (entity->action_timer == 26) {
                    advance_blink_effect_phase();
                    advance_multi_form_ring_phase();
                    beldo_pulse_fade_trigger = final_transform_phase;
                    advance_blink_effect_phase_second_copy();
                }
                if (entity->action_timer == 36) {
                    play_sound_if_enabled(AUDIO_BELDO_TRANSFORM);
                }
                if (entity->action_timer < 44) {
                    break;
                }
                entity->tail.scratch.beldo_large.pose = BELDO_FORM_THIRD;
                SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, actor->creature.facing);
                entity->action_phase++;
                break;
            }
            break;

        case BELDO_CMD_SHAKE:
            action_phase = entity->action_phase;
            switch (action_phase) {
            case BELDO_SHAKE_BEGIN:
                entity->action_phase++;
                entity->action_timer = 0;
                entity->tail.scratch.beldo_large.shake_step = 0;
            /* fallthrough */
            case BELDO_SHAKE_FACE_PLAYER:
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, facing_flags);
                entity->action_timer++;
                if (entity->action_timer & 1) {
                    entity->tail.scratch.beldo_large.shake_step = -1;
                } else {
                    entity->tail.scratch.beldo_large.shake_step = 1;
                }
                break;
            }
            break;

        case BELDO_CMD_TO_FIRST:
            action_phase = entity->action_phase;
            switch (action_phase) {
            case BELDO_CHANGE_START:
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, facing_flags);
                entity->action_phase++;
                entity->action_timer = 0;
                entity->tail.scratch.beldo_large.shake_step = 0;
                /* The encounter goes to state 2. */
                entity->tail.scratch.beldo_large.state = BELDO_STAGE_RETURN_TO_FIRST;
                break;
            case BELDO_CHANGE_WAIT:
                entity->action_timer++;
                if (entity->action_timer >= 4) {
                    entity->action_timer = 0;
                    entity->action_phase++;
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        facing_flags);
                    entity->tail.scratch.beldo_large.pose = BELDO_FORM_FIRST;
                    SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
                }
            /* fallthrough */
            case BELDO_CHANGE_FACE_PLAYER:
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, facing_flags);
                break;
            }
            break;
        }
    }

    update_actor_status_and_mp(actor);
    return 0;
}
