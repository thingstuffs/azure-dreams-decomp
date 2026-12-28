#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"


/* Returns whether the selected card channel value is nonzero. */
s32 card_boot_get_selected_channel_index(void) {
    return *card_selected_channel_alias != 0;
}
