#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draws two effect layers with opposing angles and phase-dependent sizes. */
s32 draw_counter_rotating_cylinders(OrbitBurstSpell *spell, ObjectPosition *center, SpriteFrameState *sprite) {
    s32 primary_size;
    s32 secondary_size;
    u8 fade;

    fade = ~((u8)spell->timer * 0x10);
    primary_size = (rsin((0x10 - spell->timer) << 6) * 2) >> 8;
    secondary_size = ((rsin((0x10 - spell->timer) << 6) >> 4) * 0x18) >> 8;
    draw_shaded_textured_cylinder(spell, center, sprite, spell->age << 5, 320, primary_size, BLEND_RATE_ADD_QUARTER,
                                  0x40);
    draw_shaded_textured_cylinder(spell, center, sprite, (0 - (spell->age << 22)) >> 16, 320,
                                  secondary_size, BLEND_RATE_ADD, fade);
    return 0;
}
