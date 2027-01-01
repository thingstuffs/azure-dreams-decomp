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
ActorRecord *spawn_selfi(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s16 spawn_side;
    ObjectNodeHeader *selfi_node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *spawned_actor;
    s8 saved_tile_x;
    s8 saved_tile_y;
    ActorRecord *actor;
    ActorRecord *actor_alias;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    selfi_node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (selfi_node != NULL) {
        spawned_actor = NODE_BODY(selfi_node);
        ghosh_boss_node = selfi_node;
        selfi_node->update_callback = update_selfi_motion_and_facing;
        spawned_actor->creature.species = MONSTER_SELFI;
        register_node(selfi_node, project_sprite_chain);

        position = selfi_node->position;
        position->z.w.i = spawn_height;
        sprite = selfi_node->sprite;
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

        init_actor_sprite_and_animation(selfi_node, position, sprite, spawn_flags);
        actor_alias = actor;
        actor_alias->action_id = ACTOR_STATE_NONE;
        actor_alias->route_room = ROUTE_ROOM_NONE;
        actor_alias->action_callback.handler = update_selfi_turn;
        actor_alias->action_phase = 0;
        actor_alias->tail.scratch.selfi.turn_choice_enabled = 0;
        sprite->flags |= SPRITE_HIDDEN;
        try_move_actor_to_valid_position(actor_alias, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
