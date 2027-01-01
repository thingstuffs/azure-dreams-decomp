#include "frontend/card/save_slot.h"
#include "common.h"
#include "frontend/card/decimal_format.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service/operation_state_data.h"

/* Initializes memory card support when card_first_flg is clear and resets card server state. */
void card_dev_init(void) {
    card_server_printf(card_decimal_format, card_first_flg_label, card_first_flg);
    if (card_first_flg == 0) {
        card_first_flg = 1;
        card_server_InitCARD(1);
        card_server_StartCARD();
        card_server__bu_init();
        card_server_ChangeClearPAD(0);
        dev_card_channel_completion_flags[0] = DEV_CARD_LOAD_NEEDED;
        dev_card_channel_completion_flags[1] = DEV_CARD_LOAD_NEEDED;
        card_server_bzero(card_slot_header_cache, sizeof(card_slot_header_cache));
    }
    card_dev_open_events();
    card_stable_slot_state[0] = CARD_STATUS_PENDING;
    card_stable_slot_state[1] = CARD_STATUS_PENDING;
    card_debounced_channel_flags.present[0] = CARD_PORT_ABSENT;
    card_debounced_channel_flags.present[1] = CARD_PORT_ABSENT;
    card_ui_operation_state = CARD_OPERATION_NONE;
}
