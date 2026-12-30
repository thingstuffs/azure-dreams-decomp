#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player/action_initializers.h"
#include "town/player.h"

/* Stops the town player for 60 ticks in the pose of sixty_tick_target_action_direction_frames, then goes on with the
 * handler of the current mode.
 */
void start_sixty_tick_player_wait(TownPlayerRecord *player, ObjectPosition *motion_context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(sixty_tick_target_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 0x3C;
    clear_object_velocity((motion_context));
}
