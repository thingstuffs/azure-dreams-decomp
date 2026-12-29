#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "main.h"


/* Store the supplied field values and capture the helper result. */
void card_boot_init_channel_record(CardChooserBody *chooser, ObjectNodeHeader *request, s32 mode) {
    chooser->request = request;
    chooser->mode = mode;
    chooser->selected_channel = card_boot_get_selected_channel_index();
}
