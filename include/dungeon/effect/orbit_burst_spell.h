#ifndef DUNGEON_EFFECT_ORBIT_BURST_SPELL_H
#define DUNGEON_EFFECT_ORBIT_BURST_SPELL_H

#include "dungeon/effect/spell_effect.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* OrbitBurstSpell.effect.phase. draw_orbit_burst_by_phase draws the three phases at the target. */
enum OrbitBurstPhase {
    ORBIT_BURST_BEGIN = 0,
    ORBIT_BURST_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    ORBIT_BURST_FLY = 2, /* to the target */
    ORBIT_BURST_ARRIVE = 3, /* 16 ticks, then create the orbiting sprites */
    ORBIT_BURST_ORBIT = 4, /* 32 ticks */
    ORBIT_BURST_HIT = 5, /* hit the target after 16 ticks */
    ORBIT_BURST_WAIT_PARTS = 6, /* wait until no part is left, then remove */
    ORBIT_BURST_FLY_ASTRAY = 7, /* without a target, fly ahead */
};

#define ORBIT_BURST_DRAW_REGISTRATION_ATTEMPTED 0x1

/* Body of the spell node: a sprite that flies to the target (or along the facing), then a core sprite with
 * thirty-two orbiting sprites at the target, then the hit. */
typedef struct OrbitBurstSpell {
    SpellEffectHeader effect;
    u16 flags;
    s16 direction;
    s16 timer;
    s16 duration;
    u16 age;
    s16 child_updates;
    ObjectNodeHeader *core;
    ObjectNodeHeader *orbs[32];
} OrbitBurstSpell;

void update_rise_spell(OrbitBurstSpell *spell, ObjectPosition *position, SpriteFrameState *sprite);

#endif
