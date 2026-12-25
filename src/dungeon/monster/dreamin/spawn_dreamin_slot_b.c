#include "dungeon/monster/dragon.h"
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

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/dreamin.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/naplass/allocate_kind_object.h"

typedef struct R03_80170A28_S_80170A28_2 R03_80170A28_S_80170A28_2;
typedef struct ActorActionView ActorActionView;
typedef struct ActorSpriteView ActorSpriteView;


/* Allocates and initializes a dungeon object with the requested flags and placement. */
/* Creates Dreamin with default frames at dreamin_slot_b_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_dreamin_slot_b(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_mode;
    SpriteFrameState *placement;
    ObjectPosition *base_data;
    ObjectNodeHeader *object;
    ActorRecord *extended_state;
    ActorRecord *state = NULL;
    void *body;
    s8 saved_tile_x;
    s8 saved_tile_y;
    s32 flags_14;
    s32 flags_1c;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        body = object + 1;
        state = body;
        object->update_callback = &update_monster_motion_and_facing;
        state->species = MONSTER_DREAMIN;
        register_node(object, project_sprite_chain);
        base_data = object->position;
        base_data->z.w.i = spawn_height;
        placement = object->sprite;
        spawn_mode = spawn_flags & 3;
        placement->tile_y = saved_tile_y;
        extended_state = body;
        placement->frameTable = dreamin_slot_b_direction_frames;
        placement->tile_x = saved_tile_x;
        if (spawn_mode == 1) {
            flags_14 = state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            flags_1c = state->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state->flags14 = flags_14;
            state->flags1C = flags_1c;
        } else if (spawn_mode >= 2) {
            state->flags14 |= ACTOR_CLASS_ENABLED;
            state->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~3) == 0) {
                if (!(state->flags14 & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        state->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, base_data, placement, spawn_flags);
        extended_state->action_id = ACTOR_STATE_NONE;
        extended_state->route_room = -1;
        extended_state->action_callback.address = &dispatch_dreamin_actions;
        try_move_actor_to_valid_position(extended_state, base_data, placement, state);
    }
    return state;
}
