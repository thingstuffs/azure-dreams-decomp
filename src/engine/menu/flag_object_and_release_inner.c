#include "common.h"
#include "shared/object_flags.h"

#include "engine/menu.h"
#include "engine/menu/animated_panel.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Mark the panel, its template buffer and its label for removal. */
void mark_animated_menu_panel_for_removal(AnimatedMenuPanelNode *obj, s32 unused) {
    AnimatedMenuPanelBody *inner;

    if (obj != NULL) {
        obj->header.flags |= NODE_REMOVE;
        inner = &obj->body;
        object_flag_block_store_alias = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        mark_object_removal_for_inner_release(inner->template_buffer);
        mark_object_removal_for_inner_release(inner->label);
    }
}
