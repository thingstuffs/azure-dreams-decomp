#include "common.h"
#include "frontend/libcard.h"

/* Stores the owner of the slot details panel. */
void card_boot_set_slot_details_owner(ObjectNodeHeader **dest, ObjectNodeHeader *parent) {
    *dest = parent;
}
