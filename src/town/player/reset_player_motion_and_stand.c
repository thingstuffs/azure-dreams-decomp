#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "town/player.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"




#include "town/player/sprite_frames_by_mode_and_view_angle.h"

/* Select the player's frame set at index 5 and clear the slot's motion ID. Stop in standing pose and schedule
 * dispatch by mode. */
void reset_player_motion_and_stand(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
}
