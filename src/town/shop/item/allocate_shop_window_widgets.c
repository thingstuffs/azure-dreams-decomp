#include "town/menu.h"
#include "shared/menu_display.h"
#include "engine/texture.h"

#include "town/shop/shop_window_layout_g00610.h"
#include "engine/util/field_buffer.h"

/* Allocate the shop display buffers and link its display vector. */
s32 allocate_shop_window_widgets(ShopWindow *owner, s32 entry_count)
{
    s32 success = 0;
    void *handle = rebuild_pointer_pool(owner->part_buffers, entry_count, 12);

    owner->widgets = handle;
    if (handle != 0) {
        owner->vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        owner->vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        owner->vector.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(handle, &owner->vector, 31);
        success = 1;
    }
    return success;
}
