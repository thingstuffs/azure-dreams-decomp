#include "dungeon/actor.h"
#include "shared/entity.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/maximum.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/dragon.h"
#include "dungeon/actor/state_ids.h"

/* dragon.h owns the two callback declarations but its untyped helper
 * prototypes would drop the pointer results; declare what this file uses. */

/* Allocate Maximum, set its spawn state and frames, and try a valid tile. */
ActorRecord *spawn_maximum(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *work;
    ActorRecord *actor;
    s32 left;
    s32 right;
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
        obj->update_callback = update_entity_facing_motion_and_ground;
        work->creature.species = MONSTER_MAXIMUM;
        register_node(obj, project_sprite_chain);
        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        actor = work;
        sprite->frameTable = maximum_direction_frames;
        sprite->tile_x = saved_tile_x;
        if (kind == MONSTER_SPAWN_FAMILIAR) {
            left = work->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            right = work->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            left = work->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            right = work->creature.state_flags | ACTOR_PLAYER_SIDE;
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 && !(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                left = generate_random_value();
                if (left & 1) {
                    work->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = maximum_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_without_special;
        try_move_actor_to_valid_position(actor, position, sprite, work);
    }
    return work;
}
