#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draw two concentric effect layers with phase-scaled height and radii. */
s32 draw_concentric_effect_layers(OrbitBurstSpell *spell, ObjectPosition *center, SpriteFrameState *sprite) {
    s32 wide_radius;
    s32 narrow_radius;
    s16 height;
    s32 narrow_brightness;

    narrow_brightness = (u8)spell->timer * 0x10;
    if (narrow_brightness & 0xFF) {
        narrow_brightness = COLOR_CHANNEL_MAX;
    }
    height = ((rsin(spell->timer << 6) >> 4) * 0x140) >> 8;
    wide_radius = (rsin(spell->timer << 6) * 2) >> 8;
    narrow_radius = ((rsin(spell->timer << 6) >> 4) * 0x18) >> 8;
    draw_shaded_textured_cylinder(spell, center, sprite, spell->age << 5, height,
                                  wide_radius, BLEND_RATE_ADD_QUARTER, 0x40);
    draw_shaded_textured_cylinder(spell, center, sprite, (-(spell->age << 22)) >> 16,
                                  height, narrow_radius, BLEND_RATE_ADD, narrow_brightness & 0xFF);
    return 0;
}
