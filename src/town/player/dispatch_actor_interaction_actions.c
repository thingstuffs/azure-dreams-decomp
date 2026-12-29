#include "shared/town_handler.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "town/player/init_movement_action.h"
#include "town/player/initialize_record_and_select_active_data.h"
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town.h"
#include "town/player.h"
#include "town/player/motion.h"

#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/player/coordinates.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/resource/resource_install_g00520.h"
struct TownObjectRecord;
#include "shared/town_object.h"
struct TownObjectRecord; struct ObjectPosition;
struct TownObjectRecord;
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/position.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* Standing town player: start a fall if the ground drops away, else act on Triangle, on Cross (interact or attack) or
 * on a direction. */
void dispatch_actor_interaction_actions(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 height;
    s32 action_result;
    s32 interaction_result;
    struct SVECTOR **height_data;
    GameWork *input_state = &g_game_work;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    {
        ObjectPosition *position_alias = position;

        height_data = &position_query_scratch;
        height = query_capped_surface_height(position_alias, height_data);
    }
    if ((height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity((position), height, height_data);
    }
    if (input_state->controller.pressed & PAD_TRIANGLE) {
        begin_town_player_jump(actor, (position), sprite);
        return;
    }
    if (input_state->controller.pressed & PAD_CROSS) {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != ADJACENT_NONE) {
            if (action_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(actor, position, sprite);
                return;
            }
            begin_town_player_pickup(actor, position, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            begin_town_attack_wind_up(actor, position, sprite);
            return;
        }
    } else {
        interaction_result = select_entry_by_input_direction(&town_actor_control.collider);
        if (interaction_result != DIRECTION_ENTRY_NONE) {
            if (interaction_result == DIRECTION_ENTRY_SCRIPT) {
                store_input_angle(actor);
                save_player_pose_and_schedule_mode_dispatch(actor, (position), sprite);
                actor->carried_object = 0;
                run_town_object_script(town_actor_control.collider.head.selected);
                return;
            }
            init_movement_action(actor, position, sprite);
            return;
        }

        /* A held direction starts ordinary movement only when no interaction was selected. */
        if (input_state->controller.held & PAD_DIRECTIONS) {
            initialize_motion_action(actor, position, sprite);
        }
    }
}
