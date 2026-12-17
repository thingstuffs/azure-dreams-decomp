#ifndef TOWN_SCENE_SHOP_REGISTRATION_DATA_H
#define TOWN_SCENE_SHOP_REGISTRATION_DATA_H

#include "common.h"

extern u8 D_800188D0[];
typedef struct TownValuePair {
    u8 pad_00[0x20];
    s32 result;
    s32 cached_value;
} TownValuePair;

extern TownValuePair *D_800189D0;

#endif
