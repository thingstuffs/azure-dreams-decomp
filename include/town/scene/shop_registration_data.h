#ifndef TOWN_SCENE_SHOP_REGISTRATION_DATA_H
#define TOWN_SCENE_SHOP_REGISTRATION_DATA_H

#include "common.h"

typedef struct TownShopHandle {
    u8 pad_00[0x20];
    s32 result_id;
    s32 cached_value;
} TownShopHandle;

#endif
