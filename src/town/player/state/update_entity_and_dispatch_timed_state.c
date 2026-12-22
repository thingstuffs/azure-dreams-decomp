#include "shared/town_handler.h"
#include "common.h"
#include "town/player/state_update_g00548.h"
#include "town/player/initialize_shared_scene_data.h"
#include "shared/town_object.h"
#include "town/player/action_initializers.h"
#include "town/player/state.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/item.h"

#include "town/player/move_both_components_toward_zero_direction_dependent_steps_clamping_zero_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/object/entity_record_fields.h"
#include "town/player/position.h"

/* Updates the entity and dispatches a state transition when its countdown expires. */
void update_entity_and_dispatch_timed_state(TownPlayerRecord *state_arg, ObjectPosition *position, struct SpriteFrameState *sprite) {
    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    state_arg->timer--;
    if ((s16)state_arg->timer < 0) {
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (town_interaction_pending != 0 && create_item_menu_unless_minigame(&NODE_HEADER(state_arg)->next) != 0) {
            dispatch_selected_entry_if_nonzero(town_scene_record_handlers, state_arg, sprite);
            initialize_shared_scene_data(state_arg, position, sprite);
            return;
        }
        initialize_scene_action_record(state_arg, position, sprite);
    }
}
