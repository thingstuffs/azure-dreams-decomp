#include "shared/town_handler.h"
#include "dungeon/actor/object.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "town/player/position_handlers.h"
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "town/player/object.h"

#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/player/coordinates.h"
struct TownObjectRecord;
struct ObjectPosition;
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/position.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* Short movement action: fall, let Triangle and Cross interrupt it, and end it on timeout or when
 * select_entry_by_input_direction gives no positive result. */
void update_actor_movement_actions(TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    s16 ground_height;
    s32 action_result;
    s16 ticks_left;

    resolve_collision_axis_order(position);
    store_input_angle(player);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            init_action_object(player, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity((position), ground_height, &position_query_scratch);
    }
    if (game_work->controller.pressed & PAD_TRIANGLE) {
        begin_town_player_jump(player, (position), sprite);
        return;
    }
    ticks_left = player->timer - 1;
    player->timer = ticks_left;
    if (ticks_left < 0) {
        begin_town_player_input_action(player, (position), sprite);
        return;
    }
    if (game_work->controller.pressed & PAD_CROSS) {
        action_result = select_adjacent_source_entry(player, &town_actor_control.collider);
        if (action_result != ADJACENT_NONE) {
            if (action_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(player, position, sprite);
                return;
            }
            begin_town_player_pickup(player, position, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            begin_town_attack_wind_up(player, position, sprite);
            return;
        }
    } else if (select_entry_by_input_direction(&town_actor_control.collider) <= DIRECTION_ENTRY_NONE) {
        init_interaction_fallback_action(player, position, sprite);
    }
}
