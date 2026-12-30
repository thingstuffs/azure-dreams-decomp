#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"





#include "dungeon/monster/glacier.h"
#include "dungeon/monster/glacier_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Low flag bits: 1 makes a party member, 2 or 3 a player-side actor; with no flags set it starts asleep half the
 * time unless it resists sleep. */
/* Creates Glacier with default frames at glacier_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_glacier(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 spawn_side;
    s32 property_flags;
    s32 state_flags;
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        u8 *direction_frames;

        spawned_actor = NODE_BODY(object);
        object->update_callback = update_glacier_actor;
        spawned_actor->creature.species = MONSTER_GLACIER;
        register_node(object, project_sprite_chain);

        position = object->position;
        direction_frames = glacier_direction_frames;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        actor = spawned_actor;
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
        } else if ((spawn_flags & MONSTER_SPAWN_NON_SIDE_MASK) == 0) {
            if ((spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                if ((generate_random_value() & 1) != 0) {
                    set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = glacier_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_glacier_actor_behavior;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
