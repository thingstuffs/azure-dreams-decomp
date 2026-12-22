#ifndef ENGINE_SCENE_PALETTE_RESOURCE_H
#define ENGINE_SCENE_PALETTE_RESOURCE_H

#include "engine/scene.h"

/* file_load_com decodes the location. CD command 6 also takes the
 * event payload from the second word of the same descriptor. */
typedef struct PaletteResourceDescriptor {
    PackedLoc location;
    void *event_payload;
} PaletteResourceDescriptor;

extern PaletteResourceDescriptor *palette_resource_descriptors[100];

/* Prefix at the scratch cursor after the palette load has completed. */
typedef struct LoadedPaletteHeader {
    u8 pad_00[0x18];
    s16 tile_index;
} LoadedPaletteHeader;

/* The CD command consumes the descriptor address. */
extern PackedLoc scene_texture_data_resource[];
#endif
