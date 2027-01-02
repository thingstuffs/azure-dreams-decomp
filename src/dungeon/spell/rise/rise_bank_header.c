#include "dungeon/effect/orbit_burst_spell.h"

/* Selector 10 reads the first word. The zero word aligns the following case table. */
const struct {
    void (*entry)(OrbitBurstSpell *, ObjectPosition *, SpriteFrameState *);
    u32 padding;
} rise_entry = { update_rise_spell, 0 };
