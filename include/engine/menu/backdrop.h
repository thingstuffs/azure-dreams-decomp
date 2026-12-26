#ifndef ENGINE_MENU_BACKDROP_H
#define ENGINE_MENU_BACKDROP_H

#include "common.h"

/* One 12-byte command slot of the menu and card backdrops. The tile page list takes four of them: two texture
 * windows around the textured quad, then the draw mode that ends the list; the card screen has the draw mode first. */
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

#define BACKDROP_COMMAND_SLOTS 10 /* in each of a backdrop's four lists */

#endif
