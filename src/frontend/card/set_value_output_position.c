#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "frontend/card.h"
#include "frontend/settings.h"
#include "frontend/settings/owner_linked_body.h"
#include "main/data.h"

/* Follow the settings row and mark the cursor when the screen closes. */
void set_value_output_position(SettingsOwnerLinkedBody *body, ObjectPosition *position,
                               struct SpriteFrameState *sprite) {
    SettingsScreenBody *owner = body->owner;

    if (owner->row == 0 && (owner->flags & SETTINGS_ALLOW_PARTY_ATTACK) != 0) {
        position->x.w.i = settings_cursor_toggled_x[0];
    } else {
        position->x.w.i = settings_cursor_default_x[0];
    }
    position->y.w.i = settings_cursor_y_by_row[owner->row];
    if (((s16)owner->flags & NODE_REMOVE) != 0) {
        NODE_MARK_REMOVE(body);
    }
}
