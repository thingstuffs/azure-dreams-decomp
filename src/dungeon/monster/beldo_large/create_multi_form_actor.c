#include "shared/entity.h"
#include "dungeon/monster/beldo_large_data.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/effect/sprite.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"

/* Creates the multi-form actor, hidden, and returns it. While the ending flag is set it only unblocks the center
 * tiles and returns NULL. */
ActorRecord *create_multi_form_actor(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *spawned_actor;
    s32 spawn_side;
    ObjectNodeHeader *obj;
    ActorRecord *actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    spawned_actor = NULL;
    if (unblock_center_or_clear_first_item() == 0) {
        obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        if (obj != NULL) {
            spawned_actor = NODE_BODY(obj);
            beldo_actor_node = obj;
            obj->update_callback = &update_actor_callbacks_and_motion;
            actor = NODE_BODY(obj);
            actor->creature.species = MONSTER_BELDO_LARGE;
            register_node(obj, project_sprite_chain);
            position = obj->position;
            position->z.w.i = spawn_height;
            sprite = obj->sprite;
            spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
            sprite->tile_x = tile_x;
            sprite->frameTable = beldo_initial_direction_frames;
            sprite->tile_y = tile_y;
            if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
                actor->creature.property_flags = actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
                actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
                actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
                actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
            }
            actor->tail.scratch.beldo_large.pose = BELDO_FORM_FIRST;
            sprite->flags |= SPRITE_DOUBLE_OFFSETS;
            initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
            actor->action_id = ACTOR_STATE_NONE;
            actor->route_room = ROUTE_ROOM_NONE;
            actor->action_callback.handler = update_multi_form_actor_control;
            actor->tail.scratch.beldo_large.shake_step = 0;
            sprite->flags |= SPRITE_HIDDEN;
            try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
        }
    }
    return spawned_actor;
}
