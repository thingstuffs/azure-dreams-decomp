#ifndef FRAGMENT_FRAGMENT_B7C20_H
#define FRAGMENT_FRAGMENT_B7C20_H
#include "common.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu.h"
/* The VRAM rectangle of the tile-height image upload; its readers copy it whole with unaligned word transfers. */
typedef RECT UnalignedRect __attribute__((aligned(1)));
extern UnalignedRect tile_height_upload_rect;
#include "dungeon/data.h"
#include "dungeon/level/generation_cell.h"
#endif
