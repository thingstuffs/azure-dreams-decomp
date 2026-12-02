#ifndef TOWN_SCENE_MODE_DATA_H
#define TOWN_SCENE_MODE_DATA_H

#include "common.h"

/* Current town scene dispatch mode at 0x8001967C. */
extern s32 scene_dispatch_mode_index;

/* Current town scene cell dispatch code at 0x80019AFC. */
extern s32 scene_cell_dispatch_code;

void set_scene_dispatch_mode_zero(void);

extern u8 D_80020C9C[];
extern s32 restaurant_patty_love_mode_response_pointers[];
extern void *restaurant_patty_new_mode_response_pointers[3];
extern s16 restaurant_entry_dispatch_guard_flag_id;
extern void *D_80019698[3];
extern s32 restaurant_patty_love_selector_response_pointers[];
#endif
