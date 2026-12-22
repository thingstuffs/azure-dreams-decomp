#ifndef SLUS_INDEXED_SPRITE_BUNDLE_DATA_H
#define SLUS_INDEXED_SPRITE_BUNDLE_DATA_H

#include "engine/texture/sprite_part_list.h"

typedef struct IndexedSpriteBundleEntry {
    s32 descriptor;
    SpriteBundle *resource;
} IndexedSpriteBundleEntry;

/* The resident table stores an eight-byte CD descriptor/resource address pair. */
extern IndexedSpriteBundleEntry indexed_sprite_bundle_records[];

struct SpriteBundle **load_dungeon_sprite_bundle(void);

#endif
