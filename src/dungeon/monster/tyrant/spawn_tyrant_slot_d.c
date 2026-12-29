#include "shared/entity.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "dungeon/monster/tyrant_frames.h"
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
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/actions.h"

/* Creates a Tyrant actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_tyrant_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *spawned_actor;
    ActorRecord *actor;
    s32 spawn_side;
    s32 roll;
    u16 action_state_flags;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *allocation;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *object_alias;
    void *position_alias;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    allocation = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (allocation != NULL) {
        actor = NODE_BODY(allocation);
        spawned_actor = actor;
        allocation->update_callback = update_tyrant_actor;
        spawned_actor->creature.species = MONSTER_TYRANT;
        register_node(allocation, project_sprite_chain);
        position = allocation->position;
        position->z.w.i = spawn_height;
        sprite = allocation->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        sprite->frameTable = tyrant_slot_d_direction_frames;
        sprite->tile_x = saved_tile_x;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            action_state_flags = spawned_actor->action_state_flags;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->action_state_flags = action_state_flags | TYRANT_PLAYER_SIDE;
            spawned_actor->creature.state_flags = (spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            action_state_flags = spawned_actor->action_state_flags;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->action_state_flags = action_state_flags | TYRANT_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            object_alias = allocation;
            if ((spawn_flags & ~3) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    position_alias = position;
                    roll = generate_random_value();
                    object_alias = allocation;
                    if (roll & 1) {
                        spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = tyrant_slot_d_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(allocation, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_tyrant_behavior;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        actor->tail.scratch.tyrant.element = spawned_actor->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
