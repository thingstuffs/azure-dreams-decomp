#ifndef ENGINE_SCENE_PALETTE_RESOURCE_H
#define ENGINE_SCENE_PALETTE_RESOURCE_H

#include "engine/scene/command_words.h"

extern CdReadCommand *palette_resource_descriptors[100];

/* Prefix at the scratch cursor after the palette load has completed. */
typedef struct LoadedPaletteHeader {
    u8 pad_00[0x18];
    s16 tile_index;
} LoadedPaletteHeader;

/* The CD command consumes the descriptor address. */
extern CdReadCommand scene_texture_data_resource[];
#endif
