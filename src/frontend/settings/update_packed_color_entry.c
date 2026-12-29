#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/settings.h"


/* Packs three capped source components, copies an attribute, and propagates the high-bit flag. */
void update_packed_color_entry(MainTitleValueEntry *destination) {
    SettingsScreenBody *source;
    s32 component;
    s32 byte_index;
    s32 shift;
    s32 packed_value;

    source = destination->owner;
    destination->panel.color = 0;
    for (byte_index = CHANNEL_BLUE; byte_index >= 0; byte_index--) {
        component = source->color_channels[byte_index];
        if (component >= SETTINGS_SLIDER_MAX) {
            component = COLOR_CHANNEL_MAX;
        }
        shift = byte_index * 8;
        packed_value = destination->panel.color;
        packed_value = packed_value + (component << shift);
        destination->panel.color = packed_value;
    }
    destination->panel.blend_mode = source->blend_mode;
    if ((s16)source->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(destination);
    }
}
