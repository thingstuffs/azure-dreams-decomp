#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/data.h"

#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"

/* The opcodes of execute_actor_script_command. */
enum GhoshActorCommand {
    GHOSH_ACTOR_END = 0, /* A whole byte of zero ends the script */
    GHOSH_ACTOR_ADVANCE_PATH = 0x08, /* Face the scripted direction and advance the actor along its path */
    /* Switch to the idle frames for the scripted facing unless that table is already active */
    GHOSH_ACTOR_IDLE = 0x10,
    /* Face the player and start the five-point return effect on the first action phase */
    GHOSH_ACTOR_START_RETURN_EFFECT = 0xF0,
    GHOSH_ACTOR_FRAMES_F8 = 0xF8, /* Ghosh switches to his F8 directional frames if they are not already active */
};

/* Pending actions added for GHOSH_ACTOR_START_RETURN_EFFECT. */
#define GHOSH_RETURN_PENDING_ACTIONS 2 /* Reserve two pending actions once the five-point return effect succeeds */

/* Executes the current actor script command and advances its repeat counter. */
s32 execute_actor_script_command(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 *command_stream;
    u16 command;
    s32 command_wide;
    u8 repeat_limit;
    s16 repeat_count;
    s32 opcode;
    s32 direction_index;

    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return 0;
    }

    command_stream = ghosh_script_cursor;
    command = command_stream[GHOSH_ACTION_BYTE];
    command_wide = command;
    if (command_wide == GHOSH_ACTOR_END) {
        actor->tail.scratch.ghosh.script_active = GHOSH_SCRIPT_INACTIVE;
        update_actor_status_and_mp(actor);
        return 0;
    }

    repeat_limit = command_stream[GHOSH_REPEAT_BYTE];
    repeat_count = ghosh_script_repeat_count + 1;
    ghosh_script_repeat_count = repeat_count;
    if (repeat_limit < repeat_count) {
        ghosh_script_cursor = command_stream + GHOSH_COMMAND_BYTES;
        ghosh_script_repeat_count = 0;
    }

    actor->creature.facing = (command & DIRECTION_MASK) << DIRECTION_SHIFT;
    actor->creature.action_flags |= ACTOR_ACTION_PENDING;
    opcode = command_wide & 0xF8;

    switch (opcode) {
    default:
        update_actor_status_and_mp(actor);
        return 0;

    case GHOSH_ACTOR_ADVANCE_PATH:
        advance_actor_path(actor, position, sprite, actor);
        return 0;

    case GHOSH_ACTOR_IDLE:
        if (sprite->frameTable != ghosh_idle_direction_frames) {
            sprite->frameTable = ghosh_idle_direction_frames;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, ghosh_idle_direction_frames[direction_index], 0);
        }
        break;

    case GHOSH_ACTOR_FRAMES_F8:
        if (sprite->frameTable != ghosh_actor_command_f8_direction_frames) {
            sprite->frameTable = ghosh_actor_command_f8_direction_frames;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, ghosh_actor_command_f8_direction_frames[direction_index], 0);
        }
        break;

    case GHOSH_ACTOR_START_RETURN_EFFECT:
        if (actor->action_phase == 0) {
            actor->creature.facing = get_direction_to_player(position) << DIRECTION_SHIFT;
            if (sprite->frameTable != ghosh_actor_command_f0_direction_frames) {
                sprite->frameTable = ghosh_actor_command_f0_direction_frames;
                direction_index = VIEW_DIRECTION(actor->creature.facing);
                select_sprite_entry(sprite, ghosh_actor_command_f0_direction_frames[direction_index], 0);
            }
            if (create_five_point_effect(sprite->tile_x,
                                         sprite->tile_y,
                                         actor->creature.ground_height,
                                         return_effect_sprite_source, 0x2800, RETURN_EFFECT_COLOR,
                                         start_actor_fade_effect) == NULL) {
                return 0;
            }
            actor->action_timer = 0;
            actor->action_phase++;
            g_dungeon_status.activity_counts.parts.pending_action_count += GHOSH_RETURN_PENDING_ACTIONS;
        }
        break;
    }

    update_actor_status_and_mp(actor);
    return 0;
}
