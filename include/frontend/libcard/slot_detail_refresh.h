#ifndef FRONTEND_LIBCARD_SLOT_DETAIL_REFRESH_H
#define FRONTEND_LIBCARD_SLOT_DETAIL_REFRESH_H
/* Slot detail refresh. */

#include "common.h"
#include "sdk/libc.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "frontend/libcard/save_slot_files.h"

extern u8 *card_low_space_guidance_lines[];
extern u8 card_low_space_heading_message[];
extern u8 *card_available_space_guidance_lines[];
extern const char card_available_slots_suffix_text[];

extern u8 *card_empty_slot_guidance_lines[];

#endif
