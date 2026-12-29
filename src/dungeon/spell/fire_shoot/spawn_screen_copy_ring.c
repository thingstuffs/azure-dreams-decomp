#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "shared/object_node.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "common.h"
#include "m2c_compat.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "sdk/libgte.h"

enum { RING_SAMPLE_LOW_MASK = 0x7FF };
enum { RING_SPARK_COUNT = 0x20 };


/* Spawns 32 copies of a 32-pixel screen square at (x, y, z), each moving up and outward at its own angle. */
void *spawn_screen_copy_ring(s16 x, s16 y, s16 z) {
    ObjectPosition *position;
    ObjectNodeHeader *obj;
    s32 i;
    s32 size_or_ticks;
    s32 sign_bits;
    RingSparkBody *spark;

    i = 0;
    sign_bits = -0x800;
    size_or_ticks = 0x20;
    while (i < RING_SPARK_COUNT) {
        obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (obj != NULL) {
            obj->update_callback = advance_damped_motion;
            register_node(obj, queue_linked_visible_rectangle_copies);
            position = obj->position;
            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = z;
            position->velocity_x.v = ((rcos(i * 0x80) & 0x800) ? (rcos(i * 0x80)
                | sign_bits) : (rcos(i * 0x80) & RING_SAMPLE_LOW_MASK)) << 0xB;
            position->velocity_y.v = ((rsin(i * 0x80) & 0x800) ? (rsin(i * 0x80)
                | sign_bits) : (rsin(i * 0x80) & RING_SAMPLE_LOW_MASK)) << 0xB;
            position->velocity_z.v = WORLD_UNITS(-2);
            spark = NODE_BODY(obj);
            spark->copy.width = size_or_ticks;
            spark->copy.height = size_or_ticks;
            spark->copy.delta_x = 1;
            spark->copy.delta_y = 0;
            spark->ticks_left = size_or_ticks;
        }
        i += 1;
    }
    return obj;
}
