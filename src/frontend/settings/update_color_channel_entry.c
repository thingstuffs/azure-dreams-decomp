#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"

/* Set the bar width to a quarter of its channel value and mark the bar for removal when the settings screen starts
 * to close. */
void update_color_channel_entry(MainTitleValueEntry *entry) {
    SettingsScreenBody *owner = entry->owner;
    s32 value_index = entry->slider_index;
    s16 scaled_value;

    scaled_value = owner->color_channels[value_index] >> 2;
    entry->panel.width = scaled_value;
    if ((s16)owner->flags & SETTINGS_CLOSE_CHILDREN) {
        NODE_MARK_REMOVE(entry);
    }
}
