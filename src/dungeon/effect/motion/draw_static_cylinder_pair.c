#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draw two cylindrical effect layers with opposing rotation. */
s32 draw_static_cylinder_pair(OrbitBurstSpell *spell, s32 position, s32 render_param) {
    s32 height = 0x140;
    u16 phase;

    phase = spell->age;
    draw_shaded_textured_cylinder(spell, position, render_param, (s16)(phase << 5), height, 0x20, 3, 0x40);

    phase = spell->age;
    draw_shaded_textured_cylinder(spell, position, render_param, (s16)-(phase << 6), height, 0x18, 1, 0xFF);

    return 0;
}
