#ifndef DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H
#define DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H

#include "common.h"

/* One screen rectangle in the eight-entry texture tables of the display effects. */
typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} Rect16;

typedef struct {
    Rect16 rect[8];
} RectTable;

typedef struct {
    u32 word[3];
} __attribute__((packed)) PackedVec3;

typedef struct {
    u32 word[4];
} __attribute__((packed)) PackedBlock;

typedef struct {
    u32 word[4];
} AlignedBlock;

typedef Rect16 Rect __attribute__((aligned(1)));

#endif
