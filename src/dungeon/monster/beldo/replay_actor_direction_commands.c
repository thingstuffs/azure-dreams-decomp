#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/data.h"

#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"

/* Advance the repeated command stream and apply its direction and action to the actor. */
s32 replay_actor_direction_commands(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *saved_actor;
    BeldoDirectionCommand *entry;
    u8 command;
    s32 command_byte;
    ActorRecord *dispatch_actor;
    u8 repeat_count;
    s16 repeat_index;
    s32 command_type;

    entry = beldo_effect_stream;
    command = entry->command;
    command_byte = command;
    if (command_byte == 0) {
        saved_actor = actor;
        saved_actor->tail.scratch.beldo.script_active = 0;
        dispatch_actor = actor;
    } else {
        saved_actor = actor;

        repeat_index = beldo_command_ticks + 1;
        repeat_count = entry->repeat_limit;
        beldo_command_ticks = repeat_index;
        if (repeat_count < repeat_index) {
            beldo_effect_stream = entry + 1;
            beldo_command_ticks = 0;
            saved_actor->action_phase = 0;
        }

        saved_actor->creature.facing = (command & DIRECTION_MASK) << DIRECTION_SHIFT;
        saved_actor->creature.action_flags |= ACTOR_ACTION_PENDING;

        command_type = command_byte & 0xF8;
        switch (command_type) {
        case 8:
            func_80171BE0(saved_actor, position, sprite, saved_actor);
            return 0;
        case 0x10:
            if (sprite->frameTable != beldo_reset_direction_frames) {
                sprite->frameTable = beldo_reset_direction_frames;
                select_sprite_entry(sprite,
                                    beldo_reset_direction_frames[VIEW_DIRECTION(saved_actor->creature.facing)],
                                    sprite->frame_index);
            }
            break;
        }
        dispatch_actor = saved_actor;
    }
    update_actor_status_and_mp(dispatch_actor);
    return 0;
}
