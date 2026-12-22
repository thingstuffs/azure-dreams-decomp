#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Dispatch operation 5 for the target with one value. */
void card_dev_show_overwrite_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 5, 1, result_slot);
}
