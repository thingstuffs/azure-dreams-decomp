#include "shared/actor_property_flags.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "dungeon/monster/nyuel.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/nyuel_frames.h"

/* Creates a Nyuel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_nyuel(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    u8 saved_tile_x = tile_x;
    u8 saved_tile_y = tile_y;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *allocation;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = NULL;
    allocation = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (allocation != NULL) {
        spawned_actor = NODE_BODY(allocation);
        spawned_actor->creature.species = MONSTER_NYUEL;
        register_node(allocation, project_sprite_chain);

        position = allocation->position;
        position->z.w.i = spawn_height;
        sprite = allocation->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        actor = spawned_actor;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->action_callback.handler = update_nyuel_turn;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            sprite->frameTable = nyuel_direction_frames;
        } else {
            if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
                spawned_actor->action_callback.handler = update_nyuel_turn;
                spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
                spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
                sprite->frameTable = nyuel_direction_frames;
            } else {
                if ((spawn_flags & MONSTER_SPAWN_NON_SIDE_MASK) == 0) {
                    if ((spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                        if ((generate_random_value() & 1) != 0) {
                            set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                           NEW_MONSTER_SLEEP_TIME());
                            sprite->frameTable = nyuel_sleep_direction_frames;
                        }
                    }
                    actor->action_callback.handler = update_nyuel_turn;
                    sprite->frameTable = nyuel_direction_frames;
                } else {
                    spawned_actor->action_callback.handler = update_nyuel_turn;
                    sprite->frameTable = nyuel_direction_frames;
                }
            }
        }
        allocation->update_callback = update_monster_motion_and_facing_with_facing_first;
        init_actor_sprite_and_animation(allocation, position, sprite, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
