#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Report ready for an already loaded channel or start loading when a port is ready. On load completion, mark the
 * channel loaded and report a change. */
s32 card_advance_selected_operation(void) {
    u32 operation;
    u32 card_result;
    s32 status;

    operation = card_operation_state[0];
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            {
                s32 *completion_flag;

                completion_flag = &card_slot_completion_flags[0];
                if (card_selected_channel_alias[0] != 0) {
                    completion_flag = &card_slot_completion_flags[1];
                }
                if (*completion_flag != 0) {
                    status = CARD_STATUS_READY;
                    card_operation_state[0] = CARD_OPERATION_NONE;
                } else if ((_card_status(0) & 1) != 0 ||
                           (_card_status(1) & 1) != 0) {
                    card_boot_drain_software_events();
                    do {
                        card_result = _card_load(card_selected_channel_alias[0]);
                    } while (card_result == 0);
                    card_event_backend_mode[0] = CARD_EVENTS_SOFTWARE;
                    card_operation_state[0] = CARD_OPERATION_LOAD;
                }
                return status;
            }
        case CARD_OPERATION_CLEAR:
            break;
        case CARD_OPERATION_LOAD:
            {
                s32 *completion_flag;

                completion_flag = &card_slot_completion_flags[0];
                if (card_selected_channel_alias[0] != 0) {
                    completion_flag = &card_slot_completion_flags[1];
                }
                status = CARD_STATUS_CHANGED;
                *completion_flag = 1;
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
