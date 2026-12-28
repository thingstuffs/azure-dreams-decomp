#include "shared/object_node.h"
#include "common.h"
#include "frontend/libcard/interfaces.h"


#include "modules/main_server_ship_interfaces.h"
#include "engine/menu.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "main.h"


/* Creates the save slot menu for a request: erases the temporary file, reads the directory again and builds the
 * backdrop, the slot details and the heading. */
void *card_boot_create_save_slot_menu(ObjectNodeHeader *init_value, s32 state_value)
{
    ObjectNodeHeader *object;
    CardSaveMenuBody *state;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->mode = state_value;
        card_boot_initialize_save_menu_request(state, init_value);
        card_boot_erase_temporary_file();
        card_boot_refresh_directory_summary();
        state->backdrop = create_menu_backdrop(object, 0);
        state->slot_details = card_boot_create_or_reset_slot_details(object, state->selection, 3);
        state->heading = create_save_heading(object);
        state->window_index = 0;
        object->update_callback = create_next_save_slot_window;
    }
    return object;
}
