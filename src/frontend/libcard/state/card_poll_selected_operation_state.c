#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"

/* Updates the operation state and returns its status, clearing the selected slot in state 3. */
s32 card_poll_selected_operation_state(void)
{
    s32 state;
    s32 status;

    state = card_operation_state[0];
    status = CARD_STATUS_PENDING;
    if (state != CARD_OPERATION_NONE) {
        switch (state) {
        case CARD_OPERATION_INFO:
            card_boot_drain_hardware_events();
            if (func_80069C38(card_selected_channel_alias[0]) != 0) {
                if ((func_80069C18(card_selected_channel_alias[0] != 0) & 4) != 0) {
                    card_event_backend_mode[0] = state;
                    card_operation_state[0]++;
                    break;
                }
                status = CARD_STATUS_FAILED;
                card_operation_state[0] = CARD_OPERATION_NONE;
                break;
            }
            status = CARD_STATUS_FAILED;
            card_operation_state[0] = CARD_OPERATION_NONE;
            break;
        case CARD_OPERATION_LOAD:
            {
                s32 *selected_slot;

                selected_slot = &card_slot_completion_flags[0];
                if (card_selected_channel_alias[0] != 0) {
                    selected_slot = &card_slot_completion_flags[1];
                }
                status = CARD_STATUS_UNFORMATTED;
                *selected_slot = 0;
                card_operation_state[0] = CARD_OPERATION_NONE;
            }
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}
