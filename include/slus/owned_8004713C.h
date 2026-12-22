#ifndef SLUS_OWNED_8004713C_H
#define SLUS_OWNED_8004713C_H

#include "common.h"
#include "sdk/libgpu.h"


#include "sdk/libgpu_types.h"


/* Accessed in two ways: halfwords are stored one by one, and LoadImage takes the address of D_80080B08 as its
 * rectangle. sound_idle_vsync_frame_alias is declared as exactly 8 bytes on purpose, ending where D_80080B08
 * begins; a larger declaration does not match. */
extern s16 sound_idle_vsync_frame_alias[4];

/* Upload image blocks to VRAM at offsets selected by the tile and block indices. */

#include "engine/graphics.h"

#endif
