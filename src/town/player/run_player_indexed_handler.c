#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/player.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"




#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"

/* Run the object's indexed handler, clear its table flag, and reset its state. */
void reset_player_motion_and_stand(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
}
