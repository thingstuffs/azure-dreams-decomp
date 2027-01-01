#include "shared/town_handler.h"
#include "dungeon/actor/object.h"
#include "shared/position_query.h"
struct TownPlayerRecord;
#include "town/scene/collision.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/coordinates.h"
#include "engine/script.h"
#include "town/event.h"
#include "town/event/motion.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/position.h"
#include "town/player/interaction_updates.h"
#include "town/player/input.h"
#include "town/shop.h"

#include "town/scene/resource/resource_install_g00520.h"
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/action_initializers.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* While carrying, handle drops, Triangle jumps and Cross throws. Check for a directional interaction outside the
 * monster hut before walking or standing. */
void update_actor_position_and_interaction(TownPlayerRecord *actor, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    GameWork *input_state;
    struct SVECTOR **plane_ptr;
    MovingCollider *interaction_ctrl;
    s16 ground_height;
    s16 step_sound_timer;
    s32 input_flags;
    u8 *response_script;
    TownObjectRecord *entity;
    TownStateHandler handler;

    input_state = &g_game_work;
    resolve_collision_axis_order(position);
    apply_velocity_friction(position);

    plane_ptr = &position_query_scratch;
    ground_height = query_capped_surface_height(position, plane_ptr);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            begin_town_fall_while_carrying(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity((position), ground_height, plane_ptr);
    }

    input_flags = input_state->controller.pressed;
    if (input_flags & PAD_TRIANGLE) {
        begin_town_jump_while_carrying((actor), (position), sprite);
        return;
    }
    if (input_flags & PAD_CROSS) {
        begin_town_player_throw(actor, position, sprite);
        return;
    }

    interaction_ctrl = &town_actor_control.collider;
    if ((get_status_active_entry_matching_direction(interaction_ctrl) == DIRECTION_ENTRY_SCRIPT) &&
        (is_in_monster_hut_map() == 0)) {
        select_entry_by_input_direction(interaction_ctrl);
        store_input_angle(actor);
        dispatch_selected_entry_if_nonzero(movement_interaction_direction_frames, actor, sprite);
        save_player_pose_and_stop(actor, position, sprite);

        entity = actor->carried_object;
        handler = entity->state_callback;
        if ((handler != &update_motion_toward_shared_target) && (handler != &update_motion_toward_town_target)) {
            if (handler != position_carried_object_and_dispatch) {
                actor->carried_object = NULL;
            }
        }

        response_script =
            select_carried_item_response_script(town_actor_control.collider.head.selected, actor->carried_object);
        if (response_script != NULL) {
            call_script(response_script);
        } else {
            run_town_object_script(town_actor_control.collider.head.selected);
        }
        town_player_action_callback = begin_town_actor_interaction;
        return;
    }

    if (input_state->controller.held & PAD_DIRECTIONS) {
        step_sound_timer = --actor->step_sound_timer;
        play_periodic_sound(step_sound_timer, 0xC);
        store_input_angle(actor);
        accelerate_toward_input_with_speed_cap(position);
        return;
    }

    begin_town_player_carry(actor, position, sprite);
}
