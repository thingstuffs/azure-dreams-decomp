#include "dungeon/monster/u_boat_frames.h"
#include "shared/entity.h"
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

#include "dungeon/monster/u_boat.h"
#include "dungeon/actor/state_ids.h"

/* Creates a U-Boat actor, initializes its status and tile placement, and creates a linked directional
 * display. */
ActorRecord *spawn_u_boat(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s8 saved_tile_x = tile_x;
    s8 saved_tile_y = tile_y;
    s32 spawn_side;
    u16 saved_scale_x;
    u16 saved_scale_y;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *spawned_actor;
    ActorRecord *actor;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        spawned_actor = NODE_BODY(object);
        object->update_callback = update_u_boat_motion_and_facing;
        spawned_actor->creature.species = MONSTER_U_BOAT;
        register_node(object, project_sprite_chain);

        position = object->position;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        actor = spawned_actor;
        sprite->frameTable = uboat_direction_frames;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & MONSTER_SPAWN_NON_SIDE_MASK) == 0) {
            if ((spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                if (generate_random_value() & 1) {
                    set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                   NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = uboat_sleep_direction_frames;
                }
            }
        }

        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_u_boat_turn;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);

        actor->tail.scratch.u_boat.submerged = U_BOAT_SURFACED;
        saved_scale_x = sprite->scale_x;
        saved_scale_y = sprite->scale_y;
        sprite->scale_x = 0;
        sprite->scale_y = 0;
        create_owner_linked_directional_object(actor, position, sprite);
        sprite->scale_x = saved_scale_x;
        sprite->scale_y = saved_scale_y;
    }

    return spawned_actor;
}
