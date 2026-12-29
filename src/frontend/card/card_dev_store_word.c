#include "common.h"
#include "frontend/card.h"

void card_dev_store_word(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner) {
    *dest = owner;
}
