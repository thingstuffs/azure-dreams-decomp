#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "modules/dungeon_ovl_7f535800.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/clown.h"

/* Creates a Clown actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_clown_slot_c(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 init_mode;
    s32 state_flags;
    s32 update_flags;
    SpriteFrameState *placement_data;
    ObjectPosition *config_data;
    ObjectNodeHeader *object;
    ActorRecord *extended_state;
    ActorRecord *state;
    s8 saved_tile_x;
    s8 saved_tile_y;

    state = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        state =
        NODE_BODY(object);
        object->update_callback = clown_object_callback_2;
        state->species = MONSTER_CLOWN;
        register_node(object, project_sprite_chain);
        config_data = object->position;
        config_data->z.w.i = spawn_height;
        placement_data = object->sprite;
        init_mode = init_flags & 3;
        placement_data->tile_y = saved_tile_y;
        extended_state = state;
        placement_data->frameTable = clown_slot_c_direction_frames;
        placement_data->tile_x = saved_tile_x;
        if (init_mode == 1) {
            state_flags = state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            update_flags = state->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state->flags14 = state_flags;
            state->flags1C = update_flags;
        } else if (init_mode >= 2) {
            state->flags14 |= ACTOR_CLASS_ENABLED;
            state->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((init_flags & ~3) == 0) {
            if (!(state->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    set_or_clear_actor_status_slot(state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    placement_data->frameTable = clown_slot_c_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(object, config_data, placement_data, init_flags);
        extended_state->action_id = ACTOR_STATE_NONE;
        extended_state->route_room = -1;
        extended_state->action_callback.handler = dispatch_clown_actions;
        state->flags1C |= ACTOR_HOVERING;
        extended_state->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(extended_state, config_data, placement_data, state);
    }
    return state;
}
