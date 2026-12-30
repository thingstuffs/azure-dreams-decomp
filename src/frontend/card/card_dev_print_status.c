#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/selected_channel_data.h"
#include "frontend/card/service/event_mode_data.h"

/* Print stored card state and both channel status values. */
void card_dev_print_status(void) {
    card_server_card_diagnostic_printf(dev_card_channel_format, card_selected_channel);
    card_server_card_diagnostic_printf(dev_card_operation_state_format, card_ui_operation_state);
    card_server_card_diagnostic_printf(dev_card_event_mode_format, card_ui_event_mode);
    card_server_card_diagnostic_printf(dev_card_hardware_status_format, card_dev_hardware_status);
    card_server_card_diagnostic_printf(dev_card_channel_zero_status_format, card_server__card_status(0));
    card_server_card_diagnostic_printf(dev_card_channel_one_status_format, card_server__card_status(1));
}
