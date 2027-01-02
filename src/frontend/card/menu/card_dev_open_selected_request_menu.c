#include "common.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "frontend/card/save.h"
#include "frontend/card/load.h"
#include "frontend/card/menu.h"

/* Closes the card chooser and passes the request on: mode 0 opens the screen that loads, copies or deletes saves, any
 * other mode the screen that saves. */
void card_dev_open_selected_request_menu(CardChooserBody *menu) {
    s32 mode;

    release_devkit_node_handles(NODE_HEADER(menu));
    mode = menu->mode;
    if (mode == CARD_REQUEST_MANAGE) {
        card_dev_create_load_and_manage_screen(menu->request);
        return;
    } else {
        card_dev_create_save_destination_screen(menu->request, mode);
    }
}
