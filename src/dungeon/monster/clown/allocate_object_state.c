#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/clown/allocate_object_state.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/clown.h"

/* Creates a Clown actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *allocate_object_state_and_callbacks(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 mode;
    s32 state_flags;
    s32 update_flags;
    SpriteFrameState *placement;
    ObjectPosition *config;
    ObjectNodeHeader *object;
    ActorRecord *extended_state;
    ActorRecord *state;
    void *body;
    s8 saved_tile_x;
    s8 saved_tile_y;

    state = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        body = object + 1;
        state = body;
        object->update_callback = clown_object_callback;
        state->species = MONSTER_CLOWN;
        register_node(object, project_sprite_chain);
        config = object->position;
        config->z.w.i = spawn_height;
        placement = object->sprite;
        mode = init_flags & 3;
        placement->tile_y = saved_tile_y;
        extended_state = body;
        placement->frameTable = clown_slot_a_direction_frames;
        placement->tile_x = saved_tile_x;
        if (mode == 1) {
            state_flags = state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            update_flags = state->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state->flags14 = state_flags;
            state->flags1C = update_flags;
        } else if (mode >= 2) {
            state->flags14 |= ACTOR_CLASS_ENABLED;
            state->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((init_flags & ~3) == 0) {
            if (!(state->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    set_or_clear_actor_status_slot(state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    placement->frameTable = clown_slot_a_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(object, config, placement, init_flags);
        extended_state->action_id = ACTOR_STATE_NONE;
        extended_state->route_room = -1;
        extended_state->action_callback.handler = dispatch_clown_actions;
        state->flags1C |= ACTOR_HOVERING;
        extended_state->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(extended_state, config, placement, state);
    }
    return state;
}
