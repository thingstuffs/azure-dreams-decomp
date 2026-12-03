#ifndef FRONTEND_LIBCARD_SLOT_DETAILS_H
#define FRONTEND_LIBCARD_SLOT_DETAILS_H
#include "common.h"
#include "shared/menu_display.h"

#include "frontend/libcard/display_node.h"

typedef struct CardSlotNumberText {
    u8 pad_00[8];
    char *prefix;
    char *suffix;
} CardSlotNumberText;

extern CardSlotNumberText card_slot_detail_number_affixes;

#endif
