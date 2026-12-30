#include "shared/town_handler.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "town/player/action_initializers.h"
#include "town/player/position.h"

/* Counts down a player action: selects the expiry frames while the timer is 0 and calls start_town_leap_attack when
 * it runs out. */
void invoke_handler_when_countdown_expires(TownPlayerRecord *player, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    resolve_collision_axis_order((position));
    if (player->timer == 0) {
        dispatch_selected_entry_if_nonzero(countdown_expiry_direction_frames, player, sprite);
    }
    player->timer--;
    if (player->timer <= 0) {
        start_town_leap_attack(player, position, sprite);
    }
}
