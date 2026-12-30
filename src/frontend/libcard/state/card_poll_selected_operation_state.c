#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Handles the running card request: INFO goes to the next stage or fails; LOAD clears the channel's completion flag,
 * returning unformatted. */
s32 card_poll_selected_operation_state(void)
{
    s32 operation;
    s32 status;

    operation = card_operation_state[0];
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            card_boot_drain_hardware_events();
            if (_card_clear(card_selected_channel_alias[0]) != 0) {
                if ((_card_status(card_selected_channel_alias[0] != 0) & 4) != 0) {
                    card_event_backend_mode[0] = operation;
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
                s32 *completion_flag;

                completion_flag = &card_slot_completion_flags[0];
                if (card_selected_channel_alias[0] != 0) {
                    completion_flag = &card_slot_completion_flags[1];
                }
                status = CARD_STATUS_UNFORMATTED;
                *completion_flag = 0;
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
