#ifndef TOWN_SCENE_MAP_SCENE_DATA_H
#define TOWN_SCENE_MAP_SCENE_DATA_H

#include "common.h"
#include "shared/vector.h"

extern char D_8001610C[8];
extern u8 D_8001BDB4[16];
extern u8 D_8001E20F[16];

/* Each placed callback supplies its own source array and rectangle. */
typedef struct TownBlitRect {
    SignedPair16 origin;
    s16 width;
    s16 height;
} TownBlitRect;

void blit_nonzero_u16_rectangle(u16 *source, TownBlitRect *rect);
extern u16 D_8001F2DC[];
extern TownBlitRect D_8001F2F4;

#endif
