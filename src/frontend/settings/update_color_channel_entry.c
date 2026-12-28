#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"

/* Update of a settings colour bar: its width is a quarter of its colour channel, and it is removed along with its
 * owner. */
void update_color_channel_entry(MainTitleValueEntry *entry_data) {
    SettingsScreenBody *owner = entry_data->owner;
    s32 value_index = entry_data->index;
    s16 scaled_value;

    scaled_value = owner->color_channels[value_index] >> 2;
    entry_data->panel.width = scaled_value;
    if ((s16)owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(entry_data);
    }
}
