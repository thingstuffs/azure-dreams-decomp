#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draw two cylindrical effect layers with opposing rotation. */
s32 draw_fixed_size_counter_rotating_cylinders(OrbitBurstSpell *spell, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height = 0x140;
    u16 phase;

    phase = spell->age;
    draw_shaded_textured_cylinder(spell, position, sprite, phase << 5, height, 0x20, 3, 0x40);

    phase = spell->age;
    draw_shaded_textured_cylinder(spell, position, sprite, -(phase << 6), height, 0x18, 1, 0xFF);

    return 0;
}
