#include "common.h"
#include "m2c_compat.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"   /* extern */
#include "frontend/libcard/resource.h"
#include "frontend/libcard.h"

/* Passes value, 11, and two zero arguments to card_boot_create_or_reset_message_dialog. */
void card_boot_show_load_failure_notice(struct ObjectNodeHeader *value) {
    s32 zero = 0;
    card_boot_create_or_reset_message_dialog(value, 0xb, zero, NULL);
}
