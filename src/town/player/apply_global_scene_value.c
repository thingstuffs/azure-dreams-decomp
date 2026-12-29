#include "shared/town_handler.h"
#include "shared/object_node.h"
#include "town/player.h"
struct TownPlayerRecord;


/* Gives the town player the direction frames listed for its current sprite mode, if there are any. */
void set_player_direction_frames(u8 **entries) {
    struct TownPlayerRecord *player = &town_player_record;
    dispatch_selected_entry_if_nonzero(entries, player, NODE_HEADER(player)->sprite);
}
