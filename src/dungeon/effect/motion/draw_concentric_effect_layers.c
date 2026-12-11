#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draw two concentric effect layers with phase-scaled height and radii. */
s32 draw_concentric_effect_layers(OrbitBurstSpell *spell, s32 position, s32 render_param) {
    s32 inner_radius;
    s32 outer_radius;
    s32 height;
    s32 outer_brightness;

    outer_brightness = (u8)spell->timer * 0x10;
    if (outer_brightness & 0xFF) {
        outer_brightness = 0xFF;
    }
    height = ((rsin(spell->timer << 6) >> 4) * 0x140) >> 8;
    inner_radius = (rsin(spell->timer << 6) * 2) >> 8;
    outer_radius = ((rsin(spell->timer << 6) >> 4) * 0x18) >> 8;
    draw_shaded_textured_cylinder(spell, position, render_param, (s16)(spell->age << 5), (s16)height,
                  (s16)inner_radius, 3, 0x40);
    draw_shaded_textured_cylinder(spell, position, render_param, (s16)((-( (u16)spell->age << 0x16)) >> 0x10),
                  (s16)height, (s16)outer_radius, 1, outer_brightness & 0xFF);
    return 0;
}
