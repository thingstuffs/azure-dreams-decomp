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

/* Advance the command stream and update the object's direction, animation, and effects. */
s32 advance_boss_command_stream(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 audio_param;
    s16 elapsed_ticks;
    s32 command;
    s32 opcode;
    u16 entity_flag;
    u8 command_byte;
    u8 duration;
    u8 *stream;
    void *call_obj;
    ActorRecord *obj;
    SpriteFrameState *entity;
    s32 result;
    void *old_anim;
    u8 *anim;
    u8 audio_x;
    u8 audio_y;
    s32 angle;
    u16 obj_flags;

    call_obj = actor;
    entity = sprite;
    obj = actor;
    if (entity->flags & SPRITE_UPDATED_THIS_FRAME) {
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
        GHOSH_COMMAND_ACTIVE(obj) = 0;
        update_actor_status_and_mp(obj);
        return 0;
    }

    duration = stream[0];
    elapsed_ticks = ghosh_command_ticks + 1;
    ghosh_command_ticks = elapsed_ticks;
    if (duration < elapsed_ticks) {
        ghosh_command_stream = stream + 2;
        ghosh_command_ticks = 0;
        obj->action_phase = 0;
    }

    angle = command_byte & 7;
    obj_flags = obj->action_flags;
    angle <<= 9;
    obj->facing = angle;
    obj_flags |= ACTOR_ACTION_PENDING;
    obj->action_flags = obj_flags;
    opcode = command & 0xF8;

    switch (opcode) {
    case 8:
        call_obj = obj;
        advance_boss_actor_movement_state(call_obj, position, entity, call_obj);
        result = 0;
        return result;
    case 0xC0:
        obj->action_phase = 0;
                        /* fall through */
    case 0xC8:
        update_boss_timed_animation(call_obj, position, entity, obj);
        break;
    case 0x10:
        old_anim = entity->frameTable;
        anim = ghosh_direction_frames;
        if (old_anim != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
        }
        break;
    case 0xF8:
        old_anim = entity->frameTable;
        anim = ghosh_command_f8_frames;
        if (old_anim != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
        }
        break;
    case 0xF0:
        old_anim = entity->frameTable;
        anim = ghosh_command_f0_frames;
        if (old_anim != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
        }
        break;
    case 0xE8:
        old_anim = entity->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
            create_ghosh_pulunpa_actor(entity->tile_x, entity->tile_y,
                position->z.w.i);
            retain_spawn_resource(0x15, 1);
        }
        break;
    case 0xD8:
        old_anim = entity->frameTable;
        anim = ghosh_command_e8_d8_frames;
        if (old_anim != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
            entity->flags |= SPRITE_ANIM_PAUSED;
        }
        break;
    case 0xD0:
        entity_flag = entity->flags & SPRITE_ANIM_PAUSED;
        entity->flags = entity_flag;
        if (entity_flag != 0) {
            entity->flags = 0;
        }
        break;
    case 0xE0:
        anim = ghosh_direction_frames + 0x50;
        if (entity->frameTable != anim) {
            entity->frameTable = anim;
            select_sprite_entry(entity,
                anim[VIEW_DIRECTION(obj->facing)],
                0);
            create_sprite_above_boss();
            audio_x = entity->tile_x;
            audio_y = entity->tile_y;
            audio_param = TILE_OTHER_SIDE_COUNT_MASK;
            if (obj->flags1C & ACTOR_PLAYER_SIDE) {
                audio_param = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(audio_x, audio_y, audio_param);
        }
        break;
    }
    update_actor_status_and_mp(obj);
    return 0;
}
