#ifndef DUNGEON_OVL_1876800_H
#define DUNGEON_OVL_1876800_H
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "dungeon/effect/spell_effect.h"

/* The effect's own record; the 0x20-byte ObjectNodeHeader sits right before it. */
typedef struct EffectRecord {
    FadingProjectileSpellBody *owner;
    u8 pad_04[0x44];
    u16 timer;       /* 0x48: frames to wait in state 0 */
    s16 fade_step;   /* 0x4A: brightness removed per frame in state 1 */
    s16 state;       /* 0x4C: 0 = wait, 1 = fade the sprite */
} EffectRecord;


void advance_motion_and_fade_sprite(EffectRecord *, ObjectPosition *, SpriteFrameState *);
s32 project_linked_shape_quads(void *);
struct JitteringFivePointEffect;
void animate_jittering_five_point_effect(struct JitteringFivePointEffect *effect);

#endif
