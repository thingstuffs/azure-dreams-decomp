#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "frontend/card.h"
#include "frontend/settings.h"
#include "frontend/settings/owner_linked_body.h"
#include "main/data.h"

/* Follow the settings row and mark the cursor when the screen closes. */
void set_value_output_position(SettingsOwnerLinkedBody *body, ObjectPosition *output, struct SpriteFrameState *sprite)
{
    SettingsScreenBody *owner = body->owner;

    if (owner->row == 0 && (owner->flags & 2) != 0) {
        output->x.w.i = card_value_flagged_output_x[0];
    } else {
        output->x.w.i = card_value_default_output_x[0];
    }
    output->y.w.i = card_value_output_y_by_type[owner->row];
    if (((s16)owner->flags & NODE_REMOVE) != 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
