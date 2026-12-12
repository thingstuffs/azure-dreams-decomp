#include "common.h"
#include "shared/object_node.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"

typedef void (*ItemChildHandler)(ObjectNodeHeader *);

extern ItemChildHandler indexed_record_clear_callbacks[ITEM_VIEW_CHILD_COUNT];

/* Notify the selected child, then clear the parent update callback. */
void call_indexed_handler_and_clear(ItemViewBody *record) {
    s32 handler_index = record->child_index;

    indexed_record_clear_callbacks[handler_index](record->children[handler_index]);
    NODE_HEADER(record)->update_callback = 0;
}
