#ifndef TOWN_MINIGAME_SNOWBALL_H
#define TOWN_MINIGAME_SNOWBALL_H

#include "common.h"

extern void *D_80026EE0[];
extern void *D_80026F04[];
extern void *D_80026F08[];
extern s32 D_800272C0[];
extern u8 D_800F2DC0[];
extern u8 D_800F2E08[];
extern u8 D_800F2E50[];
extern u8 D_800F2E98[];
extern u8 D_800F2EE0[];
extern u8 D_800F2F80[];
extern u8 D_800F2FE0[];

typedef struct {
    u16 x;
    u16 y;
} D_80026DE0Entry;

typedef struct PtrSet {
    void *ptr[3];
} PtrSet;

extern PtrSet D_80020048;
extern D_80026DE0Entry D_80026DE0[3][8];

#endif
