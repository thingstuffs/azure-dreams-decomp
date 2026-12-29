
#include "shared/actor_status_ids.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/monster/tyrant_frames.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/actions.h"

typedef struct T_80170AA4_S_80170AA4_2 T_80170AA4_S_80170AA4_2;
typedef struct ActorSpriteView ActorSpriteView;


/* Creates Tyrant with default frames at tyrant_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_tyrant_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *spawned_actor;
    ActorRecord *actor;
    s32 spawn_side;
    s32 roll;
    u16 action_state_flags;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *position_alias;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        actor = NODE_BODY(object);
        spawned_actor = actor;
        object->update_callback = &update_tyrant_actor;
        spawned_actor->creature.species = MONSTER_TYRANT;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        sprite->frameTable = tyrant_slot_c_direction_frames;
        sprite->tile_x = saved_tile_x;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            action_state_flags = spawned_actor->action_state_flags;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            spawned_actor->action_state_flags = action_state_flags | TYRANT_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            action_state_flags = spawned_actor->action_state_flags;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->action_state_flags = action_state_flags | TYRANT_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                position_alias = position;
                roll = generate_random_value();
                if (roll & 1) {
                    spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = tyrant_slot_c_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = &update_a_dungeon_actor_s_behavior_facing_animation_state;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        actor->tail.scratch.tyrant.element = spawned_actor->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
