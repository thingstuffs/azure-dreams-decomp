#include "common.h"
#include "frontend/libcard.h"

void card_boot_set_slot_details_owner(ObjectNodeHeader **dest, ObjectNodeHeader *parent) {
    *dest = parent;
}
