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

/* Advance the command stream and update the object's direction, animation, and effects. */
s32 advance_selfi_command_stream(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 tile_mask;
    s16 elapsed_ticks;
    s32 command;
    s32 opcode;
    u16 pause_flag;
    u8 command_byte;
    u8 duration;
    u8 *stream;
    void *call_actor;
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

    command_byte = stream[1];
    command = command_byte;
    if (command == 0) {
        GHOSH_COMMAND_ACTIVE(actor_alias) = 0;
        update_actor_status_and_mp(actor_alias);
        return 0;
    }

    duration = stream[0];
    elapsed_ticks = ghosh_command_ticks + 1;
    ghosh_command_ticks = elapsed_ticks;
    if (duration < elapsed_ticks) {
        ghosh_command_stream = stream + 2;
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
    case 8:
        call_actor = actor_alias;
        choose_selfi_move(call_actor, position, sprite_alias, call_actor);
        result = 0;
        return result;
    case 0xC0:
        actor_alias->action_phase = ACTOR_HOP_TAKE_OFF;
                        /* fall through */
    case 0xC8:
        update_selfi_hop(call_actor, position, sprite_alias, actor_alias);
        break;
    case 0x10:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_selfi_direction_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case 0xF8:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_f8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case 0xF0:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_f0_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
        }
        break;
    case 0xE8:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
            create_ghosh_pulunpa_actor(sprite_alias->tile_x, sprite_alias->tile_y,
                position->z.w.i);
            retain_spawn_resource(MONSTER_PULUNPA, MONSTER_SLOT_FLOOR);
        }
        break;
    case 0xD8:
        old_anim = sprite_alias->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            SELECT_VIEW_FRAMES(sprite_alias, anim, actor_alias->creature.facing);
            sprite_alias->flags |= SPRITE_ANIM_PAUSED;
        }
        break;
    case 0xD0:
        pause_flag = sprite_alias->flags & SPRITE_ANIM_PAUSED;
        sprite_alias->flags = pause_flag;
        if (pause_flag != 0) {
            sprite_alias->flags = 0;
        }
        break;
    case 0xE0:
        anim = ghosh_selfi_direction_frames + 0x50;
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
