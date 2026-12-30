#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"


/* Call card_boot_erase_slot_file with argument 5. */
void card_boot_erase_temporary_file(void) {
    card_boot_erase_slot_file(CARD_TEMPORARY_SUFFIX);
}
