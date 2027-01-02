#include "common.h"
#include "frontend/card.h"

/* Set the card background's owner. */
void card_background_set_owner(CardBackgroundBody *background, ObjectNodeHeader *owner) {
    background->owner = owner;
}
