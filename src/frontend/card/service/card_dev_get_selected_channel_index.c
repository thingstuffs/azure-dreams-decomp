#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service/selected_channel_data.h"

/* Returns whether the selected channel is nonzero. */
s32 card_dev_get_selected_channel_index(void) {
    return card_selected_channel != DEV_CARD_PORT_ONE;
}
