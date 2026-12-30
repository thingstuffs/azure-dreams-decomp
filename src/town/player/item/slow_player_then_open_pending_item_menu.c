#include "shared/town_handler.h"
#include "common.h"
#include "town/minigame/tako_player_controls.h"
#include "town/player/suspend_player_action.h"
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

/* Slow the player during pickup and stop when the timer turns negative. Suspend the action if a pending interaction
 * opens the item menu, otherwise stand. */
void slow_player_then_open_pending_item_menu(TownPlayerRecord *player, ObjectPosition *position,
                                             struct SpriteFrameState *sprite) {
    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    player->timer--;
    if (player->timer < 0) {
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (town_interaction_pending != 0 && create_item_menu_unless_minigame(&NODE_HEADER(player)->next) != NULL) {
            dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
            suspend_player_action(player, position, sprite);
            return;
        }
        start_player_standing(player, position, sprite);
    }
}
