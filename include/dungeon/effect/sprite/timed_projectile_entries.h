#ifndef DUNGEON_EFFECT_SPRITE_TIMED_PROJECTILE_ENTRIES_H
#define DUNGEON_EFFECT_SPRITE_TIMED_PROJECTILE_ENTRIES_H

#include "shared/sprite_source.h"
#include "dungeon/effect/spell_effect.h"

/* Spell body of the timed sprite projectile: the common prefix, two countdown words and the child flag word
 * (bit 0x8000 postpones cleanup for one update), then the travel countdown. */
typedef struct TimedSpriteSpellBody {
    SpellEffectHeader spell;
    s32 phase_ticks;
    s32 child_flags;
    u8 reserved_14[0x3C];
    s16 travel_ticks;
} TimedSpriteSpellBody;

/* One source entry is read at this address; the allocation extent is unproved. */
extern SpriteSourceEntry timed_projectile_sprite_entries;

#endif
