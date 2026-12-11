#ifndef SLUS_INDEXED_SPRITE_BUNDLE_DATA_H
#define SLUS_INDEXED_SPRITE_BUNDLE_DATA_H

#include "engine/texture/sprite_part_list.h"

typedef struct S_80048C3C_0 {
    s32 descriptor;
    SpriteBundle *resource;
} S_80048C3C_0;

/* The resident table stores an eight-byte CD descriptor/resource address pair. */
extern S_80048C3C_0 indexed_sprite_bundle_records[];

#endif
