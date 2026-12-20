#ifndef DUNGEON_EFFECT_SPRITE_DIRECTIONAL_ENTRIES_H
#define DUNGEON_EFFECT_SPRITE_DIRECTIONAL_ENTRIES_H

#include "common.h"
#include "shared/sprite_source.h"

/* Horizontal offsets indexed by the eight facing directions. The scale belongs
 * to each table. Y is an unsigned halfword for wrapping velocity arithmetic. */
typedef struct OctantStep {
    s16 x;
    u16 y;
} OctantStep;

typedef struct {
    OctantStep entries[8];
} SpriteDirectionSteps;

/* Dungeon resident source entries at 0x800DEC00; extent is not established. */
extern SpriteSourceEntry directional_sprite_entries[];

#endif
