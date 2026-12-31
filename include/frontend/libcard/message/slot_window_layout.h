#ifndef FRONTEND_LIBCARD_MESSAGE_SLOT_WINDOW_LAYOUT_H
#define FRONTEND_LIBCARD_MESSAGE_SLOT_WINDOW_LAYOUT_H
/* Occupied slot window. */

#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

#include "frontend/libcard/display_node.h"
#include "frontend/libcard/slot_list.h"

extern u8 card_boot_occupied_slot_display_payload[16];
/* Fullwidth label text decoded by decode_fullwidth_text. The declared size of two bytes decides how its
 * address is formed. */
extern u8 card_alternate_slot_label_message[2];
extern u8 *card_boot_set_centered_rectangle_b(u8 *packets, s32 width, s32 height);

#endif
