#include "dungeon/monster/baloon_frames.h"
#include "shared/entity.h"
#include "dungeon/monster/baloon.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/actor/state_ids.h"

/*
 * Spawns a hovering Baloon at the tile, on the side the two low bits of spawn_flags choose; with spawn_flags 0 it may
 * start asleep. Returns it, or 0 if no node is free.
 */
ActorRecord *spawn_baloon(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *spawned_actor;
    ActorRecord *actor;
    s32 property_flags;
    s32 roll;
    s32 state_flags;
    s8 saved_tile_x;
    s8 saved_tile_y;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        spawned_actor = NODE_BODY(obj);
        obj->update_callback = update_baloon_motion_and_facing;
        spawned_actor->creature.species = MONSTER_BALOON;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        actor = spawned_actor;
        sprite->frameTable = baloon_direction_frames;
        sprite->tile_x = saved_tile_x;
        spawned_actor->action_count = 0;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            state_flags = spawned_actor->creature.state_flags | ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    roll = generate_random_value();
                    if (roll & 1) {
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                       NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = baloon_sleep_direction_frames;
                    }
                }
            }
        }

        init_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_baloon_turn;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
