#include "shared/entity.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"

#include "dungeon/monster/ghosh.h"
#include "dungeon/actor/state_ids.h"




/* Creates the Selfi that comes with Ghosh, hidden at first, on the side the spawn flags give. Returns it, or 0 if no
 * node. */
ActorRecord *create_selfi_actor(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s16 spawn_side;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *spawned_actor;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *actor;
    ActorRecord *actor_alias;

    spawned_actor = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        spawned_actor = NODE_BODY(obj);
        ghosh_boss_node = obj;
        obj->update_callback = update_selfi_motion_and_facing;
        spawned_actor->creature.species = MONSTER_SELFI;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->frameTable = ghosh_selfi_direction_frames;
        sprite->tile_y = saved_tile_y;
        actor = spawned_actor;
        sprite->tile_x = saved_tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }

        initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor_alias = actor;
        actor_alias->action_id = ACTOR_STATE_NONE;
        actor_alias->route_room = ROUTE_ROOM_NONE;
        actor_alias->action_callback.handler = dispatch_selfi_actions;
        actor_alias->action_phase = 0;
        actor_alias->tail.scratch.ghosh_boss.boss_active = 0;
        sprite->flags |= SPRITE_HIDDEN;
        try_move_actor_to_valid_position(actor_alias, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
