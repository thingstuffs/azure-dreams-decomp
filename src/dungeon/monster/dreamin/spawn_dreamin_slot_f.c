#include "shared/entity.h"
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

/* Creates Dreamin with its default frames, applies the side flags of the spawn flags (a wild one may be asleep) and
 * tries to place it on a valid tile. Returns it, or 0 without a free node. */
ActorRecord *spawn_dreamin_slot_f(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 mode;
    SpriteFrameState *placement;
    ObjectPosition *object_data;
    ObjectNodeHeader *object;
    ActorRecord *extended_state;
    ActorRecord *state = 0;
    void *body;
    s8 saved_tile_x;
    s8 saved_tile_y;
    s32 state_flags;
    s32 pending_flags;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        body = object + 1;
        state = body;
        object->update_callback = dreamin_object_callback;
        state->creature.species = MONSTER_DREAMIN;
        register_node(object, project_sprite_chain);
        object_data = object->position;
        object_data->z.w.i = spawn_height;
        placement = object->sprite;
        mode = init_flags & MONSTER_SPAWN_SIDE_MASK;
        placement->tile_y = saved_tile_y;
        extended_state = body;
        placement->frameTable = &dreamin_slot_f_spawn_frames;
        placement->tile_x = saved_tile_x;
        if (mode == MONSTER_SPAWN_FAMILIAR) {
            state_flags = state->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            pending_flags = state->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state->creature.property_flags = state_flags;
            state->creature.state_flags = pending_flags;
        } else if (mode >= MONSTER_SPAWN_HELPER) {
            state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if ((init_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(state->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        state->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(state, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, object_data, placement, init_flags);
        extended_state->action_id = ACTOR_STATE_NONE;
        extended_state->route_room = -1;
        extended_state->action_callback.handler = dreamin_slot_f_action_callback;
        try_move_actor_to_valid_position(extended_state, object_data, placement, state);
    }
    return state;
}
