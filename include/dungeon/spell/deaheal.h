#ifndef DUNGEON_SPELL_DEAHEAL_H
#define DUNGEON_SPELL_DEAHEAL_H

#include "common.h"

/* Body of the gray sprite create_random_radial_effect places around the orbit ring spell: the spell it counts
 * updates in, the height offset and its per-update step, and the centre and base height it moves around. */
typedef struct RadialRingSpriteBody {
    struct OrbitRingSpell *spell;
    u16 height;
    u16 height_step;
    u16 center_x;
    u16 center_y;
    u16 base_z;
} RadialRingSpriteBody;

#endif
