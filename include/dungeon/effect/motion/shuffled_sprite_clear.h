#ifndef DUNGEON_EFFECT_MOTION_SHUFFLED_SPRITE_CLEAR_H
#define DUNGEON_EFFECT_MOTION_SHUFFLED_SPRITE_CLEAR_H

#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity.h"
#include "shared/sprite_part_command.h"

/* Body of the spell LoDown (SPELL_LODOWN), which lowers the level of its target. */
typedef struct LoDownSpell {
    SpellEffectHeader spell;
    /* PAD: Bytes 0x0C-0x77, 0x7C-0x7D, 0x80-0x81, 0x84-0x87, 0x8C-0x8F, 0x92-0x95 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_C[0x6C];
    u16 target_z; /* height that the sprite flies to */
    u8 draw_flags; /* value 4: the sprite node is registered for drawing */
    s8 steps_left;
    u8 pad_7C[0x2];
    s16 direction;
    u8 pad_80[0x2];
    s16 phase_ticks;
    u8 pad_84[0x4];
    s16 travel_steps;
    s16 travel_steps_squared;
    u8 pad_8C[0x4];
    s16 child_done; /* set by update_shuffled_rect_clear_effect through its parent */
    u8 pad_92[0x4];
    SpritePartTexture part;
    u8 tile_x; /* tile in front of the caster; written, never read */
    u8 tile_y;
} LoDownSpell;

/* Body of a child effect that shows a copy of its target and clears it block by block, in shuffled order, in all
 * columns at once. */
typedef struct ShuffledSpriteClearBody {
    s16 state;
    s16 timer;
    u8 pad_04[0x6];
    u16 unk_0A;
    u16 unk_0C;
    u8 pad_0E[0x12];
    SpritePartTexture part;
    ActorRecord *owner;
    ActorRecord *target;
    LoDownSpell *parent;
} ShuffledSpriteClearBody;

extern SpritePartTexture lodown_child_sprite_source;

#endif
