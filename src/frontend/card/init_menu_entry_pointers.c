#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"




/* Initialize entry pointers, per-entry defaults, and shared state defaults. */
void init_menu_entry_pointers(CardDevDialogDisplay *dialog, s32 entry_count) {
    s32 entry_index;

    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        dialog->entries[entry_index] = &dialog->display_nodes[entry_index];
        dialog->blocks[entry_index].words[0] = menu_primitive_defaults[0];
        dialog->blocks[entry_index].words[1] = menu_primitive_defaults[1];
        dialog->blocks[entry_index].words[2] = menu_primitive_defaults[2];
        dialog->blocks[entry_index].words[3] = menu_primitive_defaults[3];
        dialog->display_nodes[entry_index].block = &dialog->blocks[entry_index];
        dialog->display_nodes[entry_index].vector = &dialog->settings;
    }
    dialog->settings.rotation_xy = menu_settings_defaults[0];
    dialog->settings.rotation_z_offset_x = menu_settings_defaults[1];
    dialog->settings.offset_yz = menu_settings_defaults[2];
}
