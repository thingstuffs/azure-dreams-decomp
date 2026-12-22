#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"

/* Propagates the linked record high flag to the record and global flags. */
void remove_value_entry_with_marked_source(MainTitleValueEntry *value_entry) {
    if ((s16)value_entry->owner->flags & NODE_REMOVE) {
        NODE_HEADER(value_entry)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
