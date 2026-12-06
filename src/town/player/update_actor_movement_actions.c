#include "town/scene/collision.h"
struct TownPlayerRecord;
#include "town/player/position_handlers.h"
#include "script_symbols.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "town/player/object.h"

#include "engine/object/test_resident_bitmap_bit_api.h"                         /* extern */
#include "town/player/coordinates.h"
struct TownObjectRecord; struct ObjectPosition; void initialize_actor_action_state(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);     /* extern */
void initialize_interaction_fallback_action(struct TownPlayerRecord *record, ObjectPosition *ptr, SpriteFrameState *ptr2);
void initialize_actor_movement_interaction_action(struct TownPlayerRecord *record, ObjectPosition *ptr, void *ptr2);
#include "town/player/store_the_valid_shared_angle_in_offset_hex_10_api.h"                      /* extern */
#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"                      /* extern */
#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"      /* extern */
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"                      /* extern */
#include "town/player/position.h"

   /* &D_800CFCEF in update_actor_movement_actions */

/* Update the actor and select an action from the reference value, state flags, and timer. */
void update_actor_movement_actions(TownPlayerRecord *action, ObjectPosition *actor, struct SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s16 reference_value;
    s32 action_result;
    u16 ticks_left;

    resolve_collision_axis_order(actor);
    store_input_angle(action);
    apply_velocity_friction(actor);
    reference_value = query_capped_surface_height(actor, &position_query_scratch);
    if ((reference_value - actor->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(action, actor, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity((actor), reference_value, (struct TownVec * *)(&position_query_scratch));
    }
    if ((state->pressed_buttons) & 0x10) {
        initialize_actor_action_state(action, (actor), sprite);
        return;
    }
    ticks_left = ((u16)action->timer) - 1;
    action->timer = ticks_left;
    if ((s16) ticks_left < 0) {
        initialize_action_object_and_play_sound(action, (actor), sprite);
        return;
    }
    if ((state->pressed_buttons) & 0x40) {
        action_result = select_adjacent_source_entry(action, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                initialize_actor_movement_interaction_action(action, actor, sprite);
                return;
            }
            initialize_action_object_with_counter(action, actor, sprite);
            return;
        }
        if (test_resident_bitmap_bit(F_t_attack_enable) != 0) {
            init_threshold_countdown_action(action, actor, sprite);
            return;
        }
    } else if (select_entry_by_input_direction(&town_actor_control.collider) <= 0) {
        initialize_interaction_fallback_action(action, actor, sprite);
    }
    return;
}
