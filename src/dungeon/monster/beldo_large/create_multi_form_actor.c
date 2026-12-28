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
    ActorRecord *result;
    s32 mode;
    ObjectNodeHeader *obj;
    ActorRecord *child;
    ObjectPosition *first;
    SpriteFrameState *second;

    result = NULL;
    if (unblock_center_or_clear_first_item() == 0) {
        obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        if (obj != NULL) {
            result = NODE_BODY(obj);
            beldo_actor_node = obj;
            obj->update_callback = &update_actor_callbacks_and_motion;
            child = NODE_BODY(obj);
            child->creature.species = MONSTER_BELDO_LARGE;
            register_node(obj, project_sprite_chain);
            first = obj->position;
            first->z.w.i = spawn_height;
            second = obj->sprite;
            mode = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
            second->tile_x = tile_x;
            second->frameTable = beldo_initial_direction_frames;
            second->tile_y = tile_y;
            if (mode == MONSTER_SPAWN_FAMILIAR) {
                child->creature.property_flags = child->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
                child->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            } else if (mode >= MONSTER_SPAWN_HELPER) {
                child->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
                child->creature.state_flags |= ACTOR_PLAYER_SIDE;
            }
            child->tail.scratch.beldo_large.pose = BELDO_FORM_FIRST;
            second->flags |= SPRITE_DOUBLE_OFFSETS;
            initialize_actor_sprite_and_animation(obj, first, second, spawn_flags);
            child->action_id = ACTOR_STATE_NONE;
            child->route_room = -1;
            child->action_callback.handler = update_multi_form_actor_control;
            child->tail.scratch.beldo_large.shake_step = 0;
            second->flags |= SPRITE_HIDDEN;
            try_move_actor_to_valid_position(child, first, second, result);
        }
    }
    return result;
}
