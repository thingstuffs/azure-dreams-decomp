#include "common.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/orbit_burst_spell.h"


/*
 * Dispatches effect type 3 to concentric layers, 4 to draw_static_cylinder_pair, and 5 to draw_counter_rotating_cylinders;
 * other types draw nothing, and all paths return zero.
 */
s32 dispatch_effect_rendering(OrbitBurstSpell *spell, s32 position, s32 render_param)
{
    s32 dispatch_index;

    dispatch_index = spell->effect.phase;
    switch (dispatch_index) {
    case 3:
        draw_concentric_effect_layers(spell, position, render_param);
        return 0;
    case 4:
        draw_static_cylinder_pair(spell, position, render_param);
        return 0;
    case 5:
        draw_counter_rotating_cylinders(spell, position, render_param);
        return 0;
    case 6:
    case 2:
    case 1:
    case 0:
    default:
        return 0;
    }
}
