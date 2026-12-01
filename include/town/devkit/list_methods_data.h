#ifndef TOWN_DEVKIT_LIST_METHODS_DATA_H
#define TOWN_DEVKIT_LIST_METHODS_DATA_H

#include "common.h"

/* Devkit list owner: callbacks at +0x68 and +0x74. */
typedef struct {
    u8 pad68[0x68];
    void (*func68)(void *, void *, s32);
    u8 pad6C[8];
    void (*func74)(s32);
} DevkitListMethods;

extern DevkitListMethods *devkit_list_methods[3];

extern u8 D_80700774[16];
extern s32 D_807007B0[3];
extern u8 D_807007B4[];
extern u8 D_807007C0[];
extern u8 D_807007C8[];
extern u8 D_807007D4[16];
extern u8 D_807007FC[16];
extern u8 D_807009B8[];
extern s32 D_807009E4[];
extern s32 D_80700B04[];
extern s32 D_80700B0C;
extern u8 D_80700B94[];
extern u8 D_80700BBC[];
extern s32 * D_80700E48[];
extern s32 *D_807013B0[];
typedef struct Func808816D8Owner {
    u8 pad10[0x10];
    u8 *data;
} Func808816D8Owner;
extern Func808816D8Owner *D_80700E40[3];
extern Func808816D8Owner *D_80701000[3];

#endif
