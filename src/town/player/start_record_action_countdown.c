#include "common.h"
#include "town/player/record.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/data.h"

/* Shows direction frame set 3, clears the motion ID and installs tick_countdown_and_initialize_object with a count of
 * 21.
 */
#include "town/player/action_initializers.h"
#include "town/player/object.h"

void start_record_action_countdown(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                   struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[3], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &tick_countdown_and_initialize_object;
    player->timer = 21;
}
