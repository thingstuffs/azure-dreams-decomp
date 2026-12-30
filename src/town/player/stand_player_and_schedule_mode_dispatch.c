#include "common.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "town/player.h"
#include "town/player/handler_reset_data.h"
#include "shared/sprite_frame_state.h"

#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "town/player/object.h"
#include "shared/town_handler.h"

/* Return the player to standing: clear velocity, select standing frames, set dispatch_state_callback_by_mode and
 * clear player_handler_reset_byte. */
void stand_player_and_schedule_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    clear_object_velocity(position);
    dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
    player->sub_callback = dispatch_state_callback_by_mode;
    player_handler_reset_byte = 0;
}
