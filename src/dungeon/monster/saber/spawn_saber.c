#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"

#include "dungeon/monster/saber.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/*
 * Spawns a Saber at the tile, on the side the two low bits of spawn_flags choose; with spawn_flags 0 it may start
 * asleep. Returns it, or 0 if no node is free.
 */
ActorRecord *spawn_saber(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body_storage;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        u8 *direction_frames;

        body_storage = NODE_BODY(object);
        spawned_actor = body_storage;
        object->update_callback = update_monster_motion_and_facing_second;
        spawned_actor->creature.species = MONSTER_SABER;
        register_node(object, project_sprite_chain);

        position = object->position;
        direction_frames = saber_direction_frames;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        actor = body_storage;
        sprite->frameTable = direction_frames;
        sprite->tile_x = tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags;
            state_flags = spawned_actor->creature.state_flags;
            property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state_flags |= ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if ((spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                    if ((generate_random_value() & 1) != 0) {
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = saber_sleep_direction_frames;
                    }
                }
            }
        }

        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = saber_behavior_entry;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
