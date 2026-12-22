#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "frontend/card.h"

/* Updates object flags and display offset from its linked sub-object. */
void sync_settings_object_with_child(SettingsSyncObjectBody *body)
{
    SettingsMenuBody *sub_object = body->child;

    if (sub_object->state == 4) {
        body->panel.flags &= 0xFFFD;
    }
    if (body->state == 0) {
        body->panel.y = (sub_object->selected_item * 0x10) + 0xA0;
        if (sub_object->flags & 1) {
            NODE_MARK_REMOVE(body);
        }
    }
}
