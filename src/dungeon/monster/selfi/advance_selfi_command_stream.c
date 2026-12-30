#include "shared/monster_ids.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"



#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/actor/state.h"

#include "dungeon/monster/ghosh.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"

/* The opcodes of advance_selfi_command_stream. */
enum GhoshSelfiCommand {
    GHOSH_COMMAND_SELFI_END = 0, /* A whole byte of zero ends the stream */
    GHOSH_COMMAND_SELFI_MOVE = 0x08, /* Try to take a movement step and update the path and tile occupancy */
    /* Selfi switches to her normal standing frames for the scripted facing if needed */
    GHOSH_COMMAND_SELFI_STAND = 0x10,
    /* Reset the action phase and immediately take the first step of Selfi's hop */
    GHOSH_COMMAND_SELFI_RESTART_HOP = 0xC0,
    GHOSH_COMMAND_SELFI_UPDATE_HOP = 0xC8, /* Run Selfi's hop from its current phase through landing and recovery */
    GHOSH_COMMAND_SELFI_CLEAR_SPRITE_FLAGS = 0xD0, /* Clear all sprite flags, including any animation pause */
    /* When switching to the summon frames, select the facing pose and pause its animation */
    GHOSH_COMMAND_SELFI_HOLD_SUMMON_POSE = 0xD8,
    /* On changing frames, create a burst above Selfi and update occupancy on her tile */
    GHOSH_COMMAND_SELFI_OVERHEAD_BURST = 0xE0,
    /* When entering the summon animation, spawn Pulunpa on Selfi's tile and retain its resource */
    GHOSH_COMMAND_SELFI_SPAWN_PULUNPA = 0xE8,
    /* Selfi switches to the F0 animation for her facing unless that table is already active */
    GHOSH_COMMAND_SELFI_FRAMES_F0 = 0xF0,
    /* Selfi switches to the F8 animation for her facing unless that table is already active */
    GHOSH_COMMAND_SELFI_FRAMES_F8 = 0xF8,
};

/* Offset into ghosh_selfi_direction_frames for the overhead burst. */
enum GhoshSelfiFrameOffset {
    GHOSH_OVERHEAD_FRAMES_OFFSET = 0x50, /* Select the directional frames for the burst above Selfi */
};

/* Advance the command stream and update the object's direction, animation, and effects. */
s32 advance_selfi_command_stream(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 tile_mask;
    s16 elapsed_ticks;
    s32 command;
    s32 opcode;
    u16 pause_flag;
    u8 command_byte;
    u8 repeat_limit;
    u8 *stream;
    ActorRecord *call_actor;
    ActorRecord *actor_alias;
    SpriteFrameState *sprite_alias;
    s32 result;
    void *old_anim;
    u8 *anim;
    u8 tile_x;
    u8 tile_y;
    s32 angle;
    u16 action_flags;

    call_actor = actor;
    sprite_alias = sprite;
    actor_alias = actor;
    if (sprite_alias->flags & SPRITE_UPDATED_THIS_FRAME) {
        return 0;
    }

    stream = ghosh_command_stream;
    if (stream == 0) {
        result = 0;
        return result;
    }

    command_byte = stream[GHOSH_ACTION_BYTE];
    command = command_byte;
    if (command == GHOSH_COMMAND_SELFI_END) {
        GHOSH_COMMAND_ACTIVE(actor_alias) = GHOSH_SCRIPT_INACTIVE;
        update_actor_status_and_mp(actor_alias);
        return 0;
    }

    repeat_limit = stream[GHOSH_REPEAT_BYTE];
    elapsed_ticks = ghosh_command_ticks + 1;
    ghosh_command_ticks = elapsed_ticks;
    if (repeat_limit < elapsed_ticks) {
        ghosh_command_stream = stream + GHOSH_COMMAND_BYTES;
        ghosh_command_ticks = 0;
        actor_alias->action_phase = 0;
    }

    angle = command_byte & DIRECTION_MASK;
    action_flags = actor_alias->creature.action_flags;
    angle <<= DIRECTION_SHIFT;
    actor_alias->creature.facing = angle;
    action_flags |= ACTOR_ACTION_PENDING;
    actor_alias->creature.action_flags = action_flags;
    opcode = command & 0xF8;

    switch (opcode) {
    case GHOSH_COMMAND_SELFI_MOVE:
        call_actor = actor_alias;
        choose_selfi_move(call_actor, position, sprite_alias, call_actor);
        result = 0;
        return result;
    case GHOSH_COMMAND_SELFI_RESTART_HOP:
        actor_alias->action_phase = ACTOR_HOP_TAKE_OFF;
                        /* fall through */
    case GHOSH_COMMAND_SELFI_UPDATE_HOP:
        update_selfi_hop(call_actor, position, sprite_alias, actor_alias);
        break;
    case GHOSH_COMMAND_SELFI_STAND:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_selfi_direction_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case GHOSH_COMMAND_SELFI_FRAMES_F8:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_f8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case GHOSH_COMMAND_SELFI_FRAMES_F0:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_f0_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case GHOSH_COMMAND_SELFI_SPAWN_PULUNPA:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
            create_ghosh_pulunpa_actor(sprite_alias->tile_x, sprite_alias->tile_y,
                position->z.w.i);
            retain_spawn_resource(MONSTER_PULUNPA, MONSTER_SLOT_FLOOR);
        }
        break;
    case GHOSH_COMMAND_SELFI_HOLD_SUMMON_POSE:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
            sprite_alias->flags |= SPRITE_ANIM_PAUSED;
        }
        break;
    case GHOSH_COMMAND_SELFI_CLEAR_SPRITE_FLAGS:
        pause_flag = sprite_alias->flags & SPRITE_ANIM_PAUSED;
        sprite_alias->flags = pause_flag;
        if (pause_flag != 0) {
            sprite_alias->flags = 0;
        }
        break;
    case GHOSH_COMMAND_SELFI_OVERHEAD_BURST:
        anim = ghosh_selfi_direction_frames + GHOSH_OVERHEAD_FRAMES_OFFSET;
        if (sprite_alias->frameTable != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
            create_burst_above_selfi();
            tile_x = sprite_alias->tile_x;
            tile_y = sprite_alias->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor_alias->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }
        break;
    }
    update_actor_status_and_mp(actor_alias);
    return 0;
}
