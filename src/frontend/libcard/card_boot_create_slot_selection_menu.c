#include "common.h"
#include "shared/object_node.h"

#include "frontend/libcard/save_slot_files.h"
#include "engine/menu.h"
#include "frontend/libcard.h"
#include "frontend/card.h"
#include "main/data.h"
#include "engine/scene.h"
#include "main.h"
#include "frontend/libcard/message.h"

/* Creates the card slot menu: erases the temporary file, reads the directory summary and builds the backdrop, command
 * panel and slot details. */
ObjectNodeHeader *card_boot_create_slot_selection_menu(ObjectNodeHeader *request, s32 unused) {
    CardSlotMenuState *menu;
    ObjectNodeHeader *object;

    object = init_scene_object_in_buffer(0, &card_boot_slot_selection_menu_node, 0x1C);
    menu = NODE_BODY(object);
    card_boot_forward_load_and_manage_screen_request(menu, request);
    card_boot_erase_temporary_file();
    card_boot_refresh_directory_summary();
    menu->slot_focus = CARD_FOCUS_SLOTS;
    menu->backdrop = create_menu_backdrop(object, &menu->slot_focus);
    menu->command_panel = card_boot_create_command_panel(object);
    menu->slot_details = card_boot_create_or_reset_slot_details(object, menu->selected_slot, CARD_DETAILS_LOAD);
    menu->window_index = 0;
    object->update_callback = &create_next_card_slot_window;
    return object;
}
