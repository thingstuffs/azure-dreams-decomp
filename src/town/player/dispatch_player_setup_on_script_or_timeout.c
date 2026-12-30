#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "engine/script.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* Stop and schedule mode dispatch immediately for a pending script or map change. Otherwise wait for timeout, then
 * do the same unless flagged frames call for short standing. */
void dispatch_player_setup_on_script_or_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                                SpriteFrameState *sprite, s32 unused_arg) {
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
