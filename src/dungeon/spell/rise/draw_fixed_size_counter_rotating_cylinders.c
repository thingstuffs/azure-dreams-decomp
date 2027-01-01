#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/orbit_burst_spell.h"

/* Draw concentric cylinders of radii 32 and 24, with the inner one turning twice as fast in the opposite direction. */
s32 draw_fixed_size_counter_rotating_cylinders(OrbitBurstSpell *spell, ObjectPosition *center,
                                               SpriteFrameState *sprite) {
    s32 height = 320;
    u16 spell_age;

    spell_age = spell->age;
    draw_shaded_textured_cylinder(spell, center, sprite, spell_age << 5, height, 32, BLEND_RATE_ADD_QUARTER, 0x40);

    spell_age = spell->age;
    draw_shaded_textured_cylinder(spell, center, sprite, -(spell_age << 6), height, 24, BLEND_RATE_ADD,
                                  COLOR_CHANNEL_MAX);

    return 0;
}
