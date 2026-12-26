#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"

/* Advance the selected entry through its completion states and return its status. */
s32 card_advance_selected_operation(void)
{
    u32 state;
    s32 result;

    state = card_operation_state[0];
    result = CARD_STATUS_PENDING;
    if (state != CARD_OPERATION_NONE) {
        switch (state) {
        case CARD_OPERATION_INFO:
            {
                s32 *completion_flag;

                completion_flag = &card_slot_completion_flags[0];
                if (card_selected_channel_alias[0] != 0) {
                    completion_flag = &card_slot_completion_flags[1];
                }
                if (*completion_flag != 0) {
                    result = CARD_STATUS_READY;
                    card_operation_state[0] = CARD_OPERATION_NONE;
                } else if ((func_80069C18(0) & 1) != 0 ||
                           (func_80069C18(1) & 1) != 0) {
                    card_boot_drain_software_events();
                    do {
                        state = func_80069C08(card_selected_channel_alias[0]);
                    } while (state == 0);
                    card_event_backend_mode[0] = CARD_EVENTS_SOFTWARE;
                    card_operation_state[0] = CARD_OPERATION_LOAD;
                }
                return result;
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
                result = CARD_STATUS_CHANGED;
                *completion_flag = 1;
                card_operation_state[0] = CARD_OPERATION_NONE;
            }
            break;
        default:
            result = CARD_STATUS_FAILED;
            break;
        }
    }
    return result;
}
