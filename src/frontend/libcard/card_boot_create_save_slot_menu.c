#include "shared/object_node.h"
#include "common.h"
#include "frontend/libcard/interfaces.h"


#include "modules/main_server_ship_interfaces.h"
#include "engine/menu.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "main.h"
#include "frontend/libcard/message.h"


/* Creates the save slot menu for a request: erases the temporary file, reads the directory again and builds the
 * backdrop, the slot details and the heading. */
ObjectNodeHeader *card_boot_create_save_slot_menu(ObjectNodeHeader *request, s32 mode)
{
    ObjectNodeHeader *object;
    CardSaveMenuBody *menu;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        menu = NODE_BODY(object);
        menu->mode = mode;
        card_boot_initialize_save_menu_request(menu, request);
        card_boot_erase_temporary_file();
        card_boot_refresh_directory_summary();
        menu->backdrop = create_menu_backdrop(object, 0);
        menu->slot_details = card_boot_create_or_reset_slot_details(object, menu->selection, CARD_DETAILS_SAVE);
        menu->heading = create_save_heading(object);
        menu->window_index = 0;
        object->update_callback = create_next_save_slot_window;
    }
    return object;
}
