#ifndef FRONTEND_CARD_SAVE_COPY_COMPLETION_G00392_H
#define FRONTEND_CARD_SAVE_COPY_COMPLETION_G00392_H
/* Save copy completion; G00392; inferred-strong; CL/PD joins as listed below, no proven or weak cut crossed */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:main/func_80012358. */

#include "common.h"

struct CardSaveImage;
#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard/interfaces.h"

#include "frontend/libcard/slot_menu.h"

extern s32 card_boot_write_save_via_temporary_path(s32, struct CardSaveImage *);
extern s32 card_boot_load_save_and_clear_marker(s32, struct CardSaveImage *, s32);



#endif
