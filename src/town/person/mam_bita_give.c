#include "shared/item_ids.h"
#include "common.h"
#include "town.h"
#include "town/person.h"

/* Handles the mam_bita_give script call. */
void mam_bita_give(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_item_w0(ITEM_PITA_FRUIT, ITEM_KIND_FRUIT, 0, 0);
}
