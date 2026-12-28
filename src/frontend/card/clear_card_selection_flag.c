#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/service/operation_state_data.h"

/* Clears the card UI operation state and drains pending events. */
void card_dev_reset_operation_and_drain_events(void) {
    card_ui_operation_state = CARD_OPERATION_NONE;
    card_dev_drain_software_events();
}
