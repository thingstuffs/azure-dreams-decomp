#ifndef DUNGEON_ACTOR_SPELL_EFFECT_CACHE_DATA_H
#define DUNGEON_ACTOR_SPELL_EFFECT_CACHE_DATA_H

#include "common.h"

/* The loaded spell effect: selection in the low six bits, bit six for the alternate table; negative when none is valid. */
extern s8 spell_effect_selector_cache;

/* Load address of the spell effect code; its first word is the address of the effect routine. */
#define SPELL_EFFECT_CODE ((s32 *)0x80024000)

#endif
