#include "common.h"
#include "engine/menu.h"
#include "engine/sprite.h"
#include "engine/util.h"

/* Allocates and initializes sub-buffers, returning 1 if all steps succeed. */
s32 alloc_selection_menu_entry_buffers(MenuSelectionBody *menu, s32 entry_count) {
    void **sub_buffers = menu->buffers;
    s32 success = 0;
    void *buffer_address;

    buffer_address = rebuild_pointer_pool(sub_buffers, entry_count, 0xC);
    menu->widgets = buffer_address;
    if (buffer_address != NULL) {
        buffer_address = alloc_entry_slots(sub_buffers, 9, 0xC);
        if (buffer_address != NULL) {
            assign_menu_object_data_pointers(menu->widgets, buffer_address);
            buffer_address = append_allocated_node_body(sub_buffers, 0xC);
            success = (buffer_address != NULL);
            menu->secondary_draw_commands = buffer_address;
        }
    }
    return success;
}
