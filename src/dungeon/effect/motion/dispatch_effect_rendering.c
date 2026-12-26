#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"


/*
 * Dispatches effect type 3 to concentric layers, 4 to draw_static_cylinder_pair, and 5 to draw_counter_rotating_cylinders;
 * other types draw nothing, and all paths return zero.
 */
s32 dispatch_effect_rendering(OrbitBurstSpell *spell, s32 position, s32 render_param)
{
    switch (spell->effect.phase) {
    case ORBIT_BURST_ARRIVE:
        draw_concentric_effect_layers(spell, position, render_param);
        return 0;
    case ORBIT_BURST_ORBIT:
        draw_static_cylinder_pair(spell, position, render_param);
        return 0;
    case ORBIT_BURST_HIT:
        draw_counter_rotating_cylinders(spell, position, render_param);
        return 0;
    case ORBIT_BURST_WAIT_PARTS:
    case ORBIT_BURST_FLY:
    case ORBIT_BURST_AT_CASTER:
    case ORBIT_BURST_BEGIN:
    default:
        return 0;
    }
}
