#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "frontend/card.h"

/* Updates object flags and display offset from its linked sub-object. */
void sync_settings_object_with_child(SettingsSyncObjectBody *object)
{
    SettingsMenuBody *sub_object = object->child;

    if (sub_object->state == 4) {
        object->panel.flags &= 0xFFFD;
    }
    if (object->state == 0) {
        object->panel.y = (sub_object->selected_item * 0x10) + 0xA0;
        if (sub_object->flags & 1) {
            NODE_HEADER(object)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
