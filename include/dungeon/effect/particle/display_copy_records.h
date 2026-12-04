#ifndef DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H
#define DUNGEON_EFFECT_PARTICLE_DISPLAY_COPY_RECORDS_H

#include "common.h"

typedef struct {
    u32 word[3];
} __attribute__((packed)) PackedVec3;

typedef struct {
    u32 word[4];
} __attribute__((packed)) PackedBlock;

typedef struct {
    u32 word[4];
} AlignedBlock;

#endif
