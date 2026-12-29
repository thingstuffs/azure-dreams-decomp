#include "dungeon/monster/tyrant_frames.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/actions.h"

/* Creates Tyrant with its default frames, applies the side flags of the spawn flags (a wild one may be asleep) and
 * tries to place it on a valid tile. Returns it, or 0 without a free node. */
ActorRecord *spawn_tyrant_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *spawned_actor;
    ObjectNodeHeader *object;
    ObjectPosition *motion;
    s8 saved_tile_x;
    ActorRecord *actor;
    SpriteFrameState *sprite;
    u16 sprite_flags;

    saved_tile_x = tile_x;
    spawned_actor = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        spawned_actor = NODE_BODY(object);
        object->update_callback = update_tyrant_actor;
        spawned_actor->creature.species = MONSTER_TYRANT;
        register_node(object, project_sprite_chain);

        motion = object->position;
        motion->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_y = tile_y;
        sprite->frameTable = tyrant_slot_f_direction_frames;
        sprite->tile_x = saved_tile_x;
        actor = spawned_actor;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->action_state_flags |= TYRANT_PLAYER_SIDE;
        } else {
            if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
                spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
                spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
                spawned_actor->action_state_flags |= TYRANT_PLAYER_SIDE;
            } else {
                if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 &&
                    !(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = tyrant_slot_f_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, motion, sprite, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_tyrant_behavior;
        sprite_flags = sprite->flags;
        sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->flags = sprite_flags;
        actor->tail.scratch.tyrant.element = spawned_actor->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(actor, motion, sprite, spawned_actor);
    }
    return spawned_actor;
}
