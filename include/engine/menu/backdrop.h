#ifndef ENGINE_MENU_BACKDROP_H
#define ENGINE_MENU_BACKDROP_H

#include "common.h"

/* The backdrop uses four command slots in order. Two texture windows
 * surround the textured quad, followed by the terminating draw mode. */
typedef struct Prim12 {
    u8 flags;
    u8 code;
    u8 pad_02[2];
    u16 tpage;
    u16 clut_or_dither;
    u8 u;
    u8 v;
    u8 width;
    u8 height;
} Prim12;

#endif
