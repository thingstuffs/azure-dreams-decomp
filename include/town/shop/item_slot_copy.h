#ifndef TOWN_SHOP_ITEM_SLOT_COPY_H
#define TOWN_SHOP_ITEM_SLOT_COPY_H

#include "common.h"

typedef struct TownSlotModeDetails {
    s8 bytes[10];
} __attribute__((packed)) TownSlotModeDetails;

typedef struct TownItemSlotCopyInput {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
} TownItemSlotCopyInput;

#endif
