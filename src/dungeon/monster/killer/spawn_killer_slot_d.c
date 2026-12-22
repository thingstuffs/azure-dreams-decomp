#include "shared/actor_status_ids.h"
#include "dungeon/monster/spawn_slots.h"

#include "common.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/killer.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"

/* Allocate and initialize a dungeon node with the supplied setup and placement. */
/* Creates Killer with default frames at killer_slot_d_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *spawn_killer_slot_d(s16 setup_bits, s32 grid_x, s32 grid_y, s16 placement_value) {
    ActorRecord *state;
    ActorRecord *init_state;
    ObjectNodeHeader *node;
    u16 saved_placement;
    ObjectPosition *node_data;
    s8 saved_grid_y;
    s8 saved_grid_x;
    s32 mode;
    SpriteFrameState *placement;

    saved_grid_x = grid_x;
    saved_placement = placement_value;
    saved_grid_y = grid_y;
    grid_y = 0;
    state = (void *)grid_y;
    grid_x = 0x112;
    node = allocate_list_node(grid_x, &scene_object_list_anchor.next);
    if (node != NULL) {
        init_state = NODE_BODY(node);
        state = init_state;
        node->update_callback = &D_8015EA7C;
        state->species = MONSTER_KILLER;
        register_node(node, project_sprite_chain);
        node_data = node->position;
        node_data->z.w.i = saved_placement;
        placement = node->sprite;
        mode = setup_bits & 3;
        placement->tile_y = saved_grid_y;
        placement->frameTable = killer_slot_d_direction_frames;
        placement->tile_x = saved_grid_x;
        if (mode == 1) {
            state->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            state->flags1C |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (mode >= 2) {
            state->flags14 |= ACTOR_CLASS_ENABLED;
            state->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((s16)(setup_bits & ~3) == 0) {
                if (!(state->flags14 & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        state->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                        placement->frameTable = killer_slot_d_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(node, node_data, placement, (s16)(s32) setup_bits);
        init_state->action_id = ACTOR_STATE_NONE;
        init_state->route_room = -1;
        init_state->action_callback.handler = killer_slot_d_action_resume_address;
        try_move_actor_to_valid_position(init_state, node_data, placement, state);
    }
    return state;
}
