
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


/* Allocate a dungeon object and initialize its placement, flags, and behavior. */
/* Creates Tyrant with default frames at tyrant_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_tyrant_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *object_state;
    ActorRecord *behavior;
    s32 mode_or_roll;
    u16 state_flags;
    SpriteFrameState *placement;
    ObjectPosition *config;
    ObjectNodeHeader *object;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *init_config;

    object_state = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        behavior = NODE_BODY(object);
        object_state = behavior;
        object->update_callback = &update_tyrant_actor;
        object_state->creature.species = MONSTER_TYRANT;
        register_node(object, project_sprite_chain);
        config = object->position;
        config->z.w.i = spawn_height;
        placement = object->sprite;
        mode_or_roll = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        placement->tile_y = saved_tile_y;
        placement->frameTable = tyrant_slot_c_direction_frames;
        placement->tile_x = saved_tile_x;
        if (mode_or_roll == MONSTER_SPAWN_FAMILIAR) {
            state_flags = object_state->action_state_flags;
            object_state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            object_state->action_state_flags = state_flags | TYRANT_PLAYER_SIDE;
            object_state->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (mode_or_roll >= MONSTER_SPAWN_HELPER) {
            state_flags = object_state->action_state_flags;
            object_state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            object_state->action_state_flags = state_flags | TYRANT_PLAYER_SIDE;
            object_state->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(object_state->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                init_config = config;
                mode_or_roll = generate_random_value();
                if (mode_or_roll & 1) {
                    object_state->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(object_state, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    placement->frameTable = tyrant_slot_c_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(object, config, placement, spawn_flags);
        behavior->action_id = ACTOR_STATE_NONE;
        behavior->route_room = -1;
        behavior->action_callback.handler = &update_a_dungeon_actor_s_behavior_facing_animation_state;
        placement->flags = placement->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        behavior->tail.scratch.tyrant.element = object_state->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(behavior, config, placement, object_state);
    }
    return object_state;
}
