#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect.h"
#include "dungeon/effect/object.h"
#include "dungeon/effect/egg_bomb.h"

#ifndef NULL
#define NULL 0
#endif

/* Allocates an object, copies the source coordinates, and increments the object counter. */
void *create_egg_bomb_effect(void *source, s32 *init_value, s16 unused_dispatch_mode) {
    u16 coord_z;
    ObjectPosition *src_coords;
    ObjectNodeHeader *object;
    ObjectPosition *dst_coords;

    object = allocate_flagged_object_node(0x12);
    if (object != NULL) {
        EggBombBody *body = NODE_BODY(object);

        object->update_callback = &advance_egg_bomb_sequence;
        /* Preserve the single word copy of all four item fields. */
        *(s32 *)&body->item = *init_value;
        src_coords = NODE_HEADER(source)->position;
        dst_coords = object->position;
        dst_coords->x.w.i = src_coords->x.w.i;
        dst_coords->y.w.i = src_coords->y.w.i;
        coord_z = src_coords->z.w.i;
        dst_coords->z.w.i = coord_z;
        spawn_directed_and_scattered_particles((s16) dst_coords->x.w.i, (s16) dst_coords->y.w.i, (s16) coord_z);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return object;
}
