#include "common.h"
#include "shared/object_index_slots.h"
#include "town/player/motion.h"
#include "town/player/record.h"
#include "town/player.h"

/* Clear the indexed table entry and call initialize_target_and_handler_table. */
void clear_player_motion_entry(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    object_index_slots[player->slot].motion_id = 0;
    initialize_target_and_handler_table(player, position, sprite);
}
