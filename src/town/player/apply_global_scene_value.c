#include "shared/town_handler.h"
#include "shared/object_node.h"
#include "town/player.h"
struct TownPlayerRecord;


/* Calls dispatch_selected_entry_if_nonzero with the input value and global context. */
void set_player_direction_frames(u8 **entries) {
    struct TownPlayerRecord *context = &town_player_record;
    dispatch_selected_entry_if_nonzero(entries, context, NODE_HEADER(context)->sprite);
}
