#ifndef FRAGMENT_FRAGMENT_B7C20_H
#define FRAGMENT_FRAGMENT_B7C20_H
#include "common.h"
/* One packed eight-byte transfer value; the consumers only copy it. */
/* ABI view of the two packed words passed to the tile-height image upload. */
typedef struct { u32 word[2]; } __attribute__((packed)) TransitionWords;
extern TransitionWords tile_height_upload_rect;
#include "dungeon/data.h"
#include "dungeon/level/generation_cell.h"
extern void LoadImage(void *transfer_value, u8 *pixels);
#endif
