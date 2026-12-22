#include "common.h"

#include "frontend/card/message.h"

/* Forwards owner to init_card_message_object with fixed arguments 7, 0, 0. */
void init_card_message_object_mode_seven(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 7, 0, 0);
}
