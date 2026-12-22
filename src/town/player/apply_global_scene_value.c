#include "shared/town_handler.h"
#include "shared/object_node.h"
#include "town/player.h"
struct TownPlayerRecord;


/* Calls dispatch_selected_entry_if_nonzero with the input value and global context. */
void apply_global_scene_value(u8 **entries) {
    struct TownPlayerRecord *context = &scene_object_payload_alias;
    dispatch_selected_entry_if_nonzero(entries, context, NODE_HEADER(context)->sprite);
}
