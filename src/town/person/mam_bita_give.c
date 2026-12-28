#include "shared/item_ids.h"
#include "common.h"
#include "town.h"
#include "town/person.h"

/* Handles the mam_bita_give script call. */
void mam_bita_give(void) {
    set_item_w0(ITEM_PITA_FRUIT, ITEM_KIND_FRUIT, 0, 0);
}
