#include "common.h"
#include "shared/object_flags.h"

#include "engine/menu.h"
#include "engine/menu/animated_panel.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Sets object and global flags and processes the object's two inner values. */
void flag_object_and_release_inner(AnimatedMenuPanelNode *obj, s32 unused)
{
    AnimatedMenuPanelBody *inner;

    if (obj != 0) {
        obj->header.flags |= 0x8000;
        inner = &obj->body;
        D_800814A0_store = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        mark_object_removal_for_inner_release((u16 *)inner->template_buffer);
        mark_object_removal_for_inner_release((u16 *)(unsigned long)inner->resource_handle);
    }
}
