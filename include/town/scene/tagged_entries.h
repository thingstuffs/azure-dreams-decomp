#ifndef TOWN_SCENE_TAGGED_ENTRIES_H
#define TOWN_SCENE_TAGGED_ENTRIES_H

#include "common.h"

/* Entries written by the scene collector and cleared at its terminator. */
typedef struct SceneTaggedEntry {
    s8 id;
    s8 tag;
    s8 trailing_bytes[2];
} SceneTaggedEntry;

SceneTaggedEntry *collect_enabled_tagged_entries(SceneTaggedEntry *entries_base);

#endif
