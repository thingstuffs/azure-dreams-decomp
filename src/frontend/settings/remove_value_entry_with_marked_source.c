#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"

/* Propagates the linked record high flag to the record and global flags. */
void remove_value_entry_with_marked_source(MainTitleValueEntry *value_entry) {
    if ((s16)value_entry->owner->flags & SETTINGS_CLOSE_CHILDREN) {
        NODE_MARK_REMOVE(value_entry);
    }
}
