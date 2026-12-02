#ifndef FRONTEND_LIBCARD_SLOT_DETAIL_REFRESH_G00388_H
#define FRONTEND_LIBCARD_SLOT_DETAIL_REFRESH_G00388_H
/* Slot detail refresh; G00388; inferred-strong; CL/PD joins as listed below, no proven or weak cut crossed */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:main/func_800112D8, CL:main/func_80011390, CL:main/func_80011818, CL:main/func_800119B4, PD:main/image_25c800:800283EC. */

#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "modules/main_server_ship_interfaces.h"
#include "m2c_compat.h"

extern void strcat(void *dest, void *src);
extern void strcpy(void *dest, void *src);
extern void *card_low_space_guidance_lines[];
extern u8 card_low_space_heading_message[];
extern void *card_available_space_guidance_lines[];
extern u8 card_available_slots_suffix_text[];

extern u8 *card_empty_slot_guidance_lines[];

/* Functions defined in this translation unit. */

#endif
