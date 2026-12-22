#include "common.h"
#include "main.h"



/* Set the object's field at offset 0x20 to the supplied value. */
void card_boot_initialize_slot_menu_request(void *menu, s32 request) {
    card_boot_set_slot_menu_request(menu, request);
}
