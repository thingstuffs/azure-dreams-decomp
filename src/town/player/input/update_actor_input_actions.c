#include "shared/town_handler.h"
#include "dungeon/actor/object.h"
#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"
#include "engine/object.h"
#include "town/player.h"
#include "town/player/input.h"
#include "town/player/position.h"
#include "town.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"

/* Resolve the floor and slope before choosing a player action.
 * A pending collision suppresses both the height correction and the
 * drop response. Otherwise a drop of four units starts the action at
 * once. The interaction button checks adjacent entries before testing
 * attack availability. Without it, directional input can select an
 * entry before the fallback action. */
void update_actor_input_actions(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    GameWork *state = &g_game_work;
    s16 reference_value;
    s32 state_flags;
    s32 check_result;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    reference_value = query_capped_surface_height(position, &position_query_scratch);
    if ((reference_value - position->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    }
    else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(position, reference_value, &position_query_scratch);
    }

    state_flags = state->pressed_buttons;
    if (state_flags & PAD_TRIANGLE) {
        initialize_actor_action_state(player, position, sprite);
        return;
    }
    if (state_flags & PAD_CROSS) {
        check_result = select_adjacent_source_entry(player, &town_actor_control.collider);
        if (check_result != 0) {
            if (check_result == 2) {
                initialize_actor_movement_interaction_action(player, position, sprite);
                return;
            }
            initialize_action_object_with_counter(player, position, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(player, position, sprite);
            return;
        }
    }
    else {
        if (state->buttons & PAD_DIRECTIONS) {
            store_input_angle(player);
            if (select_entry_by_input_direction(&town_actor_control.collider) > 0) {
                return;
            }
        }
        initialize_interaction_fallback_action(player, position, sprite);
    }

}
