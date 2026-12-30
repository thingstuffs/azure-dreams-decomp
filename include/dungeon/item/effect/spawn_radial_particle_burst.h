#ifndef DUNGEON_ITEM_EFFECT_SPAWN_RADIAL_PARTICLE_BURST_H
#define DUNGEON_ITEM_EFFECT_SPAWN_RADIAL_PARTICLE_BURST_H
#include "common.h"
/* The real four-input effect consumes only the low halfwords; the legacy
 * fifth operand is unused. These externs bind that same executable symbol.
 * The legacy caller passes five full argument words (its halfword values already sign-extended). */
void transition_effect_legacy(s32 x, s32 y, s32 z, s32 elements, s32 angle) __asm__("func_80099C58");
void transition_effect_halfwords(s16 x, s16 y, s16 z, s16 flags, s32 angle) __asm__("func_80099C58");
#endif
