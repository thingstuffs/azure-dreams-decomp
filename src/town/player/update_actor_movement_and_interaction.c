#include "town/player/position_handlers.h"
#include "dungeon/actor/object.h"
struct TownPlayerRecord;
#include "town/player/position.h"
#include "town/player/interaction_updates.h"
#include "town/player/input.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/coordinates.h"
#include "engine/script.h"
#include "town.h"
#include "town/event.h"
#include "town/player/state.h"
#include "town/shop.h"
#include "town/player/object.h"

struct SpriteFrameState;
#include "town/scene/resource/resource_install_g00520.h"
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/object/entity_record_fields.h"
#include "town/player.h"
#include "town/player/item.h"
#include "town/event/motion.h"
#include "town/player/action_initializers.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* While carrying, handle a fall, Triangle jump, Square pickup or menu, Cross throw and directional interactions.
 * Start walking only if a direction is held. */
void update_actor_movement_and_interaction(TownPlayerRecord *actor, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    GameWork *input = &g_game_work;
    s16 ground_height;
    u8 *response_script;
    TownObjectRecord *carried;
    TownStateHandler carried_state_callback;

    resolve_collision_axis_order(position);
    store_input_angle(actor);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            begin_town_fall_while_carrying(actor, position, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            set_height_and_slope_velocity((position), ground_height, &position_query_scratch);
        }
    }
    if (input->controller.pressed & PAD_TRIANGLE) {
        begin_town_jump_while_carrying(actor, (position), sprite);
        return;
    }
    if (input->controller.pressed & PAD_SQUARE) {
        if ((town_actor_control.collider.head.selected != NULL) &&
            (town_actor_control.collider.head.selected->mode == COLLIDER_ITEM)) {
            sync_collision_motion_xyz(position);
            start_player_pick_up_animation(actor, position, sprite);
            town_interaction_pending = 1;
            return;
        }
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (create_item_menu_unless_minigame(&NODE_HEADER(actor)->next) != NULL) {
            set_noop_player_action(actor, position, sprite);
            town_player_action_callback = &begin_town_actor_interaction;
            return;
        }
    } else {
        if (input->controller.pressed & PAD_CROSS) {
            begin_town_player_throw(actor, position, sprite);
            return;
        }
        if ((get_status_active_entry_matching_direction(&town_actor_control.collider) == DIRECTION_ENTRY_SCRIPT) &&
            (is_in_monster_hut_map() == 0)) {
            select_entry_by_input_direction(&town_actor_control.collider);
            store_input_angle(actor);
            save_player_pose_and_stop(actor, position, sprite);
            carried = actor->carried_object;
            carried_state_callback = carried->state_callback;
            if ((carried_state_callback != &update_motion_toward_shared_target) &&
                (carried_state_callback != update_motion_toward_town_target)) {
                if (carried_state_callback != position_carried_object_and_dispatch) {
                    actor->carried_object = NULL;
                }
            }
            response_script = select_carried_item_response_script(town_actor_control.collider.head.selected,
                                                                  actor->carried_object);
            if (response_script != NULL) {
                call_script(response_script);
            } else {
                run_town_object_script(town_actor_control.collider.head.selected);
            }
            town_player_action_callback = &begin_town_actor_interaction;
            return;
        }
        if (input->controller.held & PAD_DIRECTIONS) {
            begin_town_walk_while_carrying(actor, (position), sprite);
        }
    }
}
