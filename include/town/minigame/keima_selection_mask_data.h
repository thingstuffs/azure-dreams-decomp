#ifndef TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H
#define TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H

#include "common.h"

/* Randomizing payouts clears the mask. Choosing a pair sets its two lane bits before the amount
 * is confirmed. Refunding the tickets leaves those bits set. The race compares the mask with
 * the first two finishers in either order. */
enum KeimaTicketMask {
    KEIMA_NO_SELECTION = 0x0,
    KEIMA_TICKET_01 = 0x3,
    KEIMA_TICKET_02 = 0x5,
    KEIMA_TICKET_03 = 0x9,
    KEIMA_TICKET_12 = 0x6,
    KEIMA_TICKET_13 = 0xA,
    KEIMA_TICKET_23 = 0xC,
};

extern s16 keima_selection_mask;

#endif
