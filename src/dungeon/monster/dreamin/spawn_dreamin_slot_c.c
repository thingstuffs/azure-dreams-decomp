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

/* Allocates an object and initializes its state and attached data from the supplied flags and values. */
/* Creates Dreamin with default frames at dreamin_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_dreamin_slot_c(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 init_mode;
    SpriteFrameState *data_0c;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *extended_state;
    ActorRecord *state = NULL;
    void *body;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *object_arg;
    void *data_arg;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        body = object + 1;
        state = body;
        object->update_callback = update_monster_motion_and_facing;
        state->creature.species = MONSTER_DREAMIN;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        data_0c = object->sprite;
        init_mode = init_flags & MONSTER_SPAWN_SIDE_MASK;
        data_0c->tile_y = saved_tile_y;
        extended_state = body;
        data_0c->frameTable = dreamin_slot_c_direction_frames;
        data_0c->tile_x = saved_tile_x;
        if (init_mode == MONSTER_SPAWN_FAMILIAR) {
            state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            state->creature.state_flags = (state->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (init_mode >= MONSTER_SPAWN_HELPER) {
            state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            object_arg = object;
            if ((init_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(state->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    data_arg = position;
                    if (generate_random_value() & 1) {
                        state->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(state, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, position, data_0c, init_flags);
        extended_state->action_id = ACTOR_STATE_NONE;
        extended_state->route_room = -1;
        extended_state->action_callback.handler = dispatch_dreamin_actions;
        try_move_actor_to_valid_position(extended_state, position, data_0c, state);
    }
    return state;
}
