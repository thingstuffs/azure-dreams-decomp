#include "common.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/mesh.h"


/* Creates an object with 30 randomized entries spread across six angular directions. */
void create_radial_spell_vertex_strip(ObjectNodeHeader *line)
{
    s32 entry_index;
    ObjectNodeHeader *object;
    ShadedVertexStripRecord *strip;
    InterpolatedLineBody *motion;

    object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    entry_index = 0;
    if (object != NULL) {
        object->update_callback = advance_rotating_spell_vertex_strip;
        strip = NODE_BODY(object);
        motion = NODE_BODY(line);
        strip->spell = motion->spell;
        strip->phase = VERTEX_STRIP_SPIN_UP;
        strip->phase_ticks = 0;
        strip->angle_step = 0;
        do {
            strip->radius[entry_index] = 0;
            strip->angle[entry_index] = ((entry_index % BAND_ROW_POINTS) * 0x2AA) + (rand() % 33) - 0x10;
            strip->height[entry_index] = (rand() % 9) - 4;
            entry_index++;
        } while (entry_index < 0x1E);
        register_node(object, draw_shaded_rotating_vertex_strip);
    }
}
