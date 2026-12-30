#include "common.h"
#include "shared/object_index_slots.h"
#include "town/player/motion.h"
#include "town/player/record.h"
#include "town/player.h"

/* Clear just the player's slot motion ID and call stop_player_and_schedule_mode_dispatch. */
void reset_player_motion_and_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    object_index_slots[player->slot].motion_id = 0;
    stop_player_and_schedule_mode_dispatch(player, position, sprite);
}
