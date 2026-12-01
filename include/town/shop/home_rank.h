#ifndef TOWN_SHOP_HOME_RANK_H
#define TOWN_SHOP_HOME_RANK_H

#include "common.h"

s32 get_player_homerank(void);

typedef struct {
    u8 bytes[4];
} FourBytes;

extern FourBytes D_8008925C;

#endif
