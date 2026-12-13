#include "town/menu.h"
#include "shared/menu_display.h"
#include "engine/texture.h"

#include "town/shop/shop_window_layout_g00610.h"
#include "engine/util/field_buffer.h"

/* Allocate the shop display buffers and link its display vector. */
s32 load_menu_display_resource(ShopWindow *owner, s32 resource)
{
    s32 success = 0;
    void *handle = rebuild_pointer_pool(owner->part_buffers, resource, 12);

    owner->widgets = handle;
    if (handle != 0) {
        owner->vector.words.unk0 = display_vector_defaults.unk0;
        owner->vector.words.unk4 = display_vector_defaults.unk4;
        owner->vector.words.unk8 = display_vector_defaults.unk8;
        set_menu_part_vectors(handle, &owner->vector, 31);
        success = 1;
    }
    return success;
}
