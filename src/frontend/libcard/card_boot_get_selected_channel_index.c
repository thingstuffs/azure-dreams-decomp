#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Returns whether the selected card channel value is nonzero. */
s32 card_boot_get_selected_channel_index(void) {
    return *card_selected_channel_alias != BOOT_CARD_PORT_ONE;
}
