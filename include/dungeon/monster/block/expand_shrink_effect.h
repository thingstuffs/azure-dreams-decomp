#ifndef DUNGEON_MONSTER_BLOCK_EXPAND_SHRINK_EFFECT_H
#define DUNGEON_MONSTER_BLOCK_EXPAND_SHRINK_EFFECT_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"

/* Body of the grow-then-shrink effect node: phase 0 grows and brightens, 1 sets the fade state, 2 shrinks and
 * fades; the node is removed when the timer reaches zero. The creator stores the owner actor and a sprite command. */
typedef struct ExpandShrinkEffectBody {
    /* PAD: The 112 padding bytes (and two at the end) preserve body offsets. Source and traces show no use after the
     * node clear. */
    u8 pad_00[0x1C];
    s16 phase;
    u8 pad_1E[0x6];
    s16 timer;
    s16 duration;
    u8 pad_28[0x18];
    ActorRecord *actor;
    u8 pad_44[0x36];
    SpritePartTexture sprite_source;
} ExpandShrinkEffectBody;

/* Values of ExpandShrinkEffectBody.phase. */
enum BlockSpellEffectPhase {
    BLOCK_SPELL_GROW_AND_BRIGHTEN = 0, /* The rotating copy grows and brightens until it reaches full effect size */
    BLOCK_SPELL_FLASH = 1, /* The copy flashes for one tick at full additive blending before it begins to fade */
    /* The spinning copy shrinks and fades with quarter additive blending until its timer expires */
    BLOCK_SPELL_SHRINK_AND_FADE = 2,
};

/* The flash phase of ExpandShrinkEffectBody sets the brightness of the sprite copy. */
enum BlockSpellBrightness {
    BLOCK_SPELL_FLASH_LEVEL = 0x50, /* Set all channels to the flash level before the shrinking copy fades */
};

#endif
