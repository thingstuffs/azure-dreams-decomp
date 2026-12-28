#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "main.h"


/* Store the supplied field values and capture the helper result. */
void card_boot_init_channel_record(CardChooserBody *chooser, ObjectNodeHeader *request, s32 value_00) {
    chooser->request = request;
    chooser->mode = value_00;
    chooser->selected_channel = card_boot_get_selected_channel_index();
}
