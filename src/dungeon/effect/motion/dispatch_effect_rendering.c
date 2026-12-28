#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"


/*
 * Dispatches effect type 3 to concentric layers, 4 to draw_fixed_size_counter_rotating_cylinders, and 5 to draw_counter_rotating_cylinders;
 * other types draw nothing, and all paths return zero.
 */
s32 draw_orbit_burst_by_phase(OrbitBurstSpell *spell, ObjectPosition *position, SpriteFrameState *sprite)
{
    switch (spell->effect.phase) {
    case ORBIT_BURST_ARRIVE:
        draw_concentric_effect_layers(spell, position, sprite);
        return 0;
    case ORBIT_BURST_ORBIT:
        draw_fixed_size_counter_rotating_cylinders(spell, position, sprite);
        return 0;
    case ORBIT_BURST_HIT:
        draw_counter_rotating_cylinders(spell, position, sprite);
        return 0;
    case ORBIT_BURST_WAIT_PARTS:
    case ORBIT_BURST_FLY:
    case ORBIT_BURST_AT_CASTER:
    case ORBIT_BURST_BEGIN:
    default:
        return 0;
    }
}
