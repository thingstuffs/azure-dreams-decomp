#ifndef SLUS_INDEXED_SPRITE_BUNDLE_DATA_H
#define SLUS_INDEXED_SPRITE_BUNDLE_DATA_H

#include "engine/texture/sprite_part_list.h"

struct CdReadCommand;
typedef struct IndexedSpriteBundleEntry {
    struct CdReadCommand *command;
    SpriteBundle *resource;
} IndexedSpriteBundleEntry;

/* One row for each bundle: its read command, two words long, and the address that the command reads to. */
extern IndexedSpriteBundleEntry indexed_sprite_bundle_records[];

struct SpriteBundle **load_dungeon_sprite_bundle(void);

#endif
