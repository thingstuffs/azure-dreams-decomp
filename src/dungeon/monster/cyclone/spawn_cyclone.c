#include "shared/sprite_part_command.h"
#include "shared/actor_status_flags.h"
#include "engine/graphics.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"

#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/state_ids.h"

/* Low flag bits: 1 makes a party member, 2 or 3 a player-side actor; with no flags set it starts asleep half the
 * time unless it resists sleep. */
/* Creates Cyclone with frames at cyclone_move_direction_frames, loads a palette row from cyclone_palette_row, and attempts tile
 * placement. */
ActorRecord *spawn_cyclone(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *obj;
    ActorRecord *spawned_actor = NULL;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    s8 saved_tile_x = tile_x;
    s8 saved_tile_y = tile_y;

    obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        SpritePartCommand *cursor;
        s32 part_index;
        RECT palette_row;
        s16 palette_y;

        spawned_actor = NODE_BODY(obj);
        obj->update_callback = update_cyclone_motion_and_facing;
        spawned_actor->creature.species = MONSTER_CYCLONE;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        sprite->tile_x = saved_tile_x;
        actor = spawned_actor;
        sprite->frameTable = cyclone_move_direction_frames;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                       NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = cyclone_sleep_direction_frames;
                    }
                }
            }
        }

        init_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_cyclone_turn;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;

        part_index = 0;

        cursor = sprite->source;
        while (1) {
            if (!(cursor[part_index].flags & SPRITE_PART_CALLBACK)) {
                cursor = sprite->source;
                palette_y = (cursor[part_index].clut >> CLUT_Y_SHIFT) - 1;
                break;
            }
            part_index++;
        }
        palette_row.y = palette_y;
        actor->tail.scratch.cyclone.base_clut = palette_y << CLUT_Y_SHIFT;
        palette_row.w = 256;
        palette_row.x = 0;
        palette_row.h = 1;
        LoadImage(&palette_row, cyclone_palette_row);
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
