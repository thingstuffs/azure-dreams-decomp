#include "shared/entity.h"
#include "dungeon/monster/spawn_slots.h"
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
#include "dungeon/monster/dreamin.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"
#include "dungeon/monster/naplass/allocate_kind_object.h"

/* Creates Dreamin with default frames at dreamin_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_dreamin_slot_c(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *actor;
    ActorRecord *spawned_actor = NULL;
    void *body;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *object_alias;
    void *position_alias;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        body = object + 1;
        spawned_actor = body;
        object->update_callback = update_monster_motion_and_facing;
        spawned_actor->creature.species = MONSTER_DREAMIN;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = init_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        actor = body;
        sprite->frameTable = dreamin_slot_c_direction_frames;
        sprite->tile_x = saved_tile_x;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->creature.state_flags = (spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            object_alias = object;
            if ((init_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    position_alias = position;
                    if (generate_random_value() & 1) {
                        spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, position, sprite, init_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_dreamin_actions;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
