#ifndef TOWN_DEVKIT_SHOP_SELECTION_DATA_H
#define TOWN_DEVKIT_SHOP_SELECTION_DATA_H

#include "common.h"

/* Current shop selection word at 0x80701DC8. */
extern s32 devkit_shop_selection;

/* Selected shop row, the word before it. */
extern s32 devkit_selected_shop_row;

extern s32 D_807014C8[];
extern u16 D_80701DCE[];
extern s16 *D_80701DEC[];
extern s32 D_80701DC4_0[];
extern s32 D_80701DC4_1[];
extern s32 D_80701DC4_2[];
extern s32 D_80701DC4_3[];
extern s32 D_80701DC8_0[];
extern s32 D_80701DC8_1[];
extern char D_80701FCC[];
extern char D_80701FD8[];
extern char D_80701FE0[];
extern char sno_label[];
extern u8 D_807000C4[];
extern u8 D_80700670[];
#endif
