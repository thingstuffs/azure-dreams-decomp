#include "shared/town_handler.h"
#include "shared/object_node.h"
struct TownPlayerRecord;
extern struct TownPlayerRecord scene_object_payload_alias;


/* Calls dispatch_selected_entry_if_nonzero with the input value and global context. */
void apply_global_scene_value(unsigned char **entries) {
    struct TownPlayerRecord *context = &scene_object_payload_alias;
    dispatch_selected_entry_if_nonzero(entries, context, NODE_HEADER(context)->sprite);
}
