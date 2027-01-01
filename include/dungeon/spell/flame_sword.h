#ifndef DUNGEON_SPELL_FLAME_SWORD_H
#define DUNGEON_SPELL_FLAME_SWORD_H

#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"

/* Body of the tinted sprite copy spell: the common spell prefix, then the countdown and flag halfwords of
 * the copy sequence; the burst effects it spawns keep a pointer to it and set bit 0x8000 of its flags. */
typedef struct TintedSpriteCopySpell {
    SpellEffectHeader effect;
    u8 reserved_0c[0x44];
    u16 ticks_left;
    u16 flags;
} TintedSpriteCopySpell;

typedef struct AttachedSpriteBurst {
    TintedSpriteCopySpell *parent;
    u8 reserved_04[8];
    s16 origin_x, origin_y, origin_z;
    u8 reserved_12[0x0a];
    Fixed1616 x, y, z;
    u8 reserved_28[0x20];
    s16 ticks;
    s16 reserved_4a;
    s16 phase;
} AttachedSpriteBurst;

typedef struct DriftingEffect {
    TintedSpriteCopySpell *parent;
} DriftingEffect;

void update_flame_sword_spell(TintedSpriteCopySpell *action, ObjectPosition *saved_position);

#endif
