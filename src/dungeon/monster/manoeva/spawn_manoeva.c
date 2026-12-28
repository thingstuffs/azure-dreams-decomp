#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/system/random.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"



/* Allocate Manoeva, set its spawn state, frames and strength variant, and try a valid tile. */
ActorRecord *spawn_manoeva(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *work;
    ActorRecord *actor;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *body;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        body = obj + 1;
        work = body;
        obj->update_callback = update_manoeva_actor_callbacks_and_floor_motion;
        work->creature.species = MONSTER_MANOEVA;
        register_node(obj, project_sprite_chain);
        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        actor = work;
        sprite->frameTable = manoeva_direction_frames;
        if (kind == MONSTER_SPAWN_FAMILIAR) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 && !(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = manoeva_sleep_frames;
                }
            }
            if (entity_spawn_variant_code < 10) {
                actor->tail.scratch.manoeva.action.parts.mode = 2;
            } else if (entity_spawn_variant_code < 20) {
                actor->tail.scratch.manoeva.action.parts.mode = 1;
            } else {
                actor->tail.scratch.manoeva.action.parts.mode = 0;
            }
        }
        initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_manoeva_behavior;
        create_terrain_scaled_actor_effect(obj, &work->creature.facing, &actor->action_id,
                                           &actor->action_state_flags);
        try_move_actor_to_valid_position(actor, position, sprite, work);
    }
    return work;
}
