#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Show message 15 for the owner until *result_slot becomes zero. */
void card_dev_show_copying_progress(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 0xf, CARD_DIALOG_PROGRESS, result_slot);
}
