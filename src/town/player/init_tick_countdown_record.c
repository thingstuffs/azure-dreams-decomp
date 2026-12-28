#include "common.h"
#include "town/player/action_initializers.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"

/* Select the target countdown frames, stop the player and set resume_player_dispatch_on_timeout with a timer of
 * 16. */
void init_tick_countdown_record(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_countdown_direction_frames, player, sprite);
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 0x10;
    clear_object_velocity(position);
}
