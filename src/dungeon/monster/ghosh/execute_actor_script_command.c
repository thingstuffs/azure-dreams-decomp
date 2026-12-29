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
    command = command_stream[1];
    command_wide = command;
    if (command_wide == 0) {
        actor->tail.scratch.ghosh.script_active = 0;
        update_actor_status_and_mp(actor);
        return 0;
    }

    repeat_limit = command_stream[0];
    repeat_count = ghosh_script_repeat_count + 1;
    ghosh_script_repeat_count = repeat_count;
    if (repeat_limit < repeat_count) {
        ghosh_script_cursor = command_stream + 2;
        ghosh_script_repeat_count = 0;
    }

    actor->creature.facing = (command & DIRECTION_MASK) << DIRECTION_SHIFT;
    actor->creature.action_flags |= ACTOR_ACTION_PENDING;
    opcode = command_wide & 0xF8;

    switch (opcode) {
    default:
        update_actor_status_and_mp(actor);
        return 0;

    case 8:
        advance_actor_path(actor, position, sprite, actor);
        return 0;

    case 0x10:
        if (sprite->frameTable != ghosh_idle_direction_frames) {
            sprite->frameTable = ghosh_idle_direction_frames;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, ghosh_idle_direction_frames[direction_index], 0);
        }
        break;

    case 0xF8:
        if (sprite->frameTable != ghosh_actor_command_f8_direction_frames) {
            sprite->frameTable = ghosh_actor_command_f8_direction_frames;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, ghosh_actor_command_f8_direction_frames[direction_index], 0);
        }
        break;

    case 0xF0:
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
                              return_effect_sprite_source, 0x2800, 0x208020,
                              start_actor_fade_effect) == 0) {
                return 0;
            }
            actor->action_timer = 0;
            actor->action_phase++;
            g_dungeon_status.activity_counts.parts.pending_action_count += 2;
        }
        break;

    }

    update_actor_status_and_mp(actor);
    return 0;
}
