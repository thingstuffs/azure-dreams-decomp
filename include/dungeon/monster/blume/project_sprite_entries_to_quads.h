#ifndef DUNGEON_OVL_DD9000_P03_H
#define DUNGEON_OVL_DD9000_P03_H
/* cfail-repair: tf7-phase1-cache-v3 */
#include "common.h"
#include "slus/data.h"
/* Keep this bank's existing matrix return contract pending its own probe. */
#define RotMatrix __sdk_RotMatrix
#include "sdk/libgte.h"
#undef RotMatrix
#ifndef NULL
#define NULL 0
#endif
#include "shared/game_work.h"


typedef struct T_80170874_S_80DB9000_1 {
    u8 pad_00[0x4E];
    union {
        s16 s16;
        u16 u16;
    } unk_4E;
    u16 unk_50;
} T_80170874_S_80DB9000_1;

typedef struct T_80170874_S_80DB9000_2 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} T_80170874_S_80DB9000_2;

typedef struct T_80170874_S_80DB9000_3 {
    u8 pad_00[0x8];
    void * unk_08;
    union {
        s32 s32;
        struct {
            u8 pad_0C[0x3];
            u8 unk_0F;
        } u8;
    } unk_0C;
    u16 unk_10;
    u16 unk_12;
    u16 unk_14;
    u16 unk_16;
    u16 unk_18;
    u16 unk_1A;
    u16 unk_1C;
    u16 unk_1E;
    u16 unk_20;
    u16 unk_22;
} T_80170874_S_80DB9000_3;

typedef struct T_80170874_S_80DB9000_7 {
    u8 unk_00;
    u8 unk_01;
    u8 pad_02[0x2];
    u16 unk_04;
    u16 unk_06;
    union {
        struct {
            u8 unk_00;
            u8 unk_01;
            u8 unk_02;
            u8 unk_03;
        } u8;
        void * void_ptr;
    } unk_08;
    u8 pad_0C[0x10];
    s32 unk_1C;
} T_80170874_S_80DB9000_7;

typedef struct T_80170874_S_80DB9000_9 {
    union {
        s32 s32;
        struct {
            u8 pad_00[0x3];
            s8 unk_03;
        } s8;
    } unk_00;
    s32 unk_04;
    u16 unk_08;
    u16 unk_0A;
    s16 unk_0C;
    s16 unk_0E;
    u16 unk_10;
    u16 unk_12;
    union {
        s16 s16;
        u8 u8;
    } unk_14;
    u16 unk_16;
    u16 unk_18;
    u16 unk_1A;
    union {
        s16 s16;
        struct {
            u8 pad_1C[0x1];
            u8 unk_1D;
        } u8;
    } unk_1C;
    u8 pad_1E[0x2];
    u16 unk_20;
    s16 unk_22;
    union {
        s16 s16;
        struct {
            u8 unk_24;
            u8 unk_25;
        } u8;
    } unk_24;
} T_80170874_S_80DB9000_9;


extern void RotMatrix();
#endif
