#include "frontend/settings/title_and_settings_callbacks.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/settings.h"

/* Load a table value divided by four and propagate the source flag. */
void update_volume_slider_entry(MainTitleValueEntry *value_entry) {
    value_entry->panel.width = volume_slider_levels[value_entry->slider_index] >> 2;
    if ((s16)value_entry->owner->flags & SETTINGS_CLOSE_CHILDREN) {
        NODE_MARK_REMOVE(value_entry);
    }
}
