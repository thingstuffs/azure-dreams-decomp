#include "common.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player.h"

/* Shows the pick-up frames, clears the motion ID, stops the player and starts a count of 6. */
void start_player_six_tick_pick_up(TownPlayerRecord *player, ObjectPosition *position,
                                   struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(pick_up_direction_frames, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = resume_player_dispatch_on_timeout;
    player->timer = 6;
    clear_object_velocity((position));
}
