#include "common.h"
#include "shared/object_node.h"

#include "modules/main_server_ship_interfaces.h"
#include "engine/menu.h"
#include "frontend/libcard.h"
#include "frontend/card.h"
#include "main/data.h"
#include "engine/scene.h"
#include "main.h"


/* Creates the card slot menu: erases the temporary file, reads the directory summary and builds the backdrop, command
 * panel and slot details. */
void *card_boot_create_slot_selection_menu(ObjectNodeHeader *init_value, s32 unused) {
    CardSlotMenuState *state;
    ObjectNodeHeader *object;

    object = initialize_scene_object_in_buffer(0, &card_boot_slot_selection_menu_node, 0x1C);
    state = NODE_BODY(object);
    card_boot_initialize_slot_menu_request(state, init_value);
    card_boot_erase_temporary_file();
    card_boot_refresh_directory_summary();
    state->slot_focus = 1;
    state->backdrop = create_menu_backdrop(object, &state->slot_focus);
    state->command_panel = card_boot_create_command_panel(object);
    state->slot_details = card_boot_create_or_reset_slot_details(object, state->selected_slot, 0);
    state->window_index = 0;
    object->update_callback = &create_next_card_slot_window;
    return object;
}
