#include "common.h"
#include "engine/graphics.h"
#include "engine/menu/entry_words.h"
#include "slus/data.h"

/*
 * Initializes the sub-objects at offsets 0 and 0x18 from shared templates.
 *
 * --- gcc 2.7.2 -O2 -fno-expensive-optimizations translation unit ---
 */
void init_panel_prims(PrimitivePairEntry *object)
{
    fill_primitive_pair(object, panel_primary_primitive_template);
    build_tinted_gradient_rect((u8 *)(object + 2), panel_primary_primitive_template, panel_gradient_primitive_template);
}
