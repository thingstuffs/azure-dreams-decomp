#ifndef TOWN_SCENE_SERVICE_CARPENTER_ROW_DATA_H
#define TOWN_SCENE_SERVICE_CARPENTER_ROW_DATA_H

#include "common.h"

typedef struct CarpenterServiceRow {
    u8 pad_00[0x20];
    s32 result;
    s32 index;
} CarpenterServiceRow;

extern CarpenterServiceRow *carpenter_current_row_pointer;

#endif
