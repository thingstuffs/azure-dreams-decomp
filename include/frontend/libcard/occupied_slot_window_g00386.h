#ifndef FRONTEND_LIBCARD_OCCUPIED_SLOT_WINDOW_G00386_H
#define FRONTEND_LIBCARD_OCCUPIED_SLOT_WINDOW_G00386_H
/* Occupied slot window; G00386; inferred-strong; CL/PD joins as listed below, no proven or weak cut crossed */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:main/func_800105A0, CL:main/func_80010B18, CL:main/func_80010C44, CL:main/func_80010D64. */

#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

#include "frontend/libcard/display_node.h"
#include "frontend/libcard/slot_list.h"

extern u8 card_boot_occupied_slot_display_payload[16];
/* Fullwidth label text decoded by decode_fullwidth_text; two bytes in this compiler view (gp-relative). */
extern u8 card_alternate_slot_label_message[2];
extern u8 *func_80023BE4(u8 *packets, s32 width, s32 height);


#endif
