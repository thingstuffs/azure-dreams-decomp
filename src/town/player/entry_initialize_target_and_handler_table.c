#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "engine/script.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* After the timer, start the flagged action if its frames are selected, else set up the target; set it up at once if
 * a script or map change is pending. */
void dispatch_player_setup_on_script_or_timeout(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_arg) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        player->timer--;
        if (player->timer > 0) {
            return;
        }
        if (player->direction_frames == flagged_action_direction_frames) {
            start_player_short_standing(player, position, sprite);
            return;
        }
    }
    stop_player_and_schedule_mode_dispatch(player, position, sprite);
}
