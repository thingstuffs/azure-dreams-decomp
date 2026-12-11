#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "dungeon/effect/orbit_burst_spell.h"





/* Draws two effect layers with opposing angles and phase-dependent sizes. */
s32 draw_counter_rotating_cylinders(OrbitBurstSpell *spell, MovingPosition *center, s32 unused_value) {
    s32 primary_size;
    s32 secondary_size;
    u8 fade;

    fade = ~((u8)spell->timer * 0x10);
    primary_size = (s32) (rsin((0x10 - spell->timer) << 6) * 2) >> 8;
    secondary_size = (s32) ((rsin((0x10 - spell->timer) << 6) >> 4) * 0x18) >> 8;
    draw_shaded_textured_cylinder(spell, center, unused_value, (s16) (spell->age << 5), 0x140, (s32) (s16) primary_size, 3, 0x40);
    draw_shaded_textured_cylinder(spell, center, unused_value, (s16) ((s32) (0 - ((u16)spell->age << 0x16)) >> 0x10), 0x140,
        (s32) (s16) secondary_size, 1, fade & 0xFF);
    return 0;
}
