#ifndef FRONTEND_LIBCARD_OCCUPIED_SLOT_WINDOW_G00386_H
#define FRONTEND_LIBCARD_OCCUPIED_SLOT_WINDOW_G00386_H
/* Occupied slot window. */

#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

#include "frontend/libcard/display_node.h"
#include "frontend/libcard/slot_list.h"

extern u8 card_boot_occupied_slot_display_payload[16];
/* Fullwidth label text decoded by decode_fullwidth_text. Declared as two bytes on purpose; otherwise the access does not match. */
extern u8 card_alternate_slot_label_message[2];
extern u8 *func_80023BE4(u8 *packets, s32 width, s32 height);


#endif
