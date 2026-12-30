#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Returns the first value in card_operation_state. */
s32 card_boot_get_operation_state(void) {
    return card_operation_state[0];
}
