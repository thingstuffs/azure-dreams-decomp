#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Show message 4 for the owner until *result_slot becomes zero. */
void card_dev_show_formatting_progress(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 4, 2, result_slot);
}
