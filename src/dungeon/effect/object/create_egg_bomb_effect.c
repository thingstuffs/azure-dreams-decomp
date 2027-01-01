#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect.h"
#include "dungeon/effect/object.h"
#include "dungeon/effect/egg_bomb.h"

/* Starts the egg bomb effect at the actor with a copy of the item and counts a pending action. Returns the object, or
 * NULL. */
ObjectNodeHeader *create_egg_bomb_effect(ActorRecord *actor, DungeonItemEntry *item, s16 unused_dispatch_mode) {
    s16 coord_z;
    ObjectPosition *src_coords;
    ObjectNodeHeader *object;
    ObjectPosition *dst_coords;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        EggBombBody *body = NODE_BODY(object);

        object->update_callback = &update_egg_bomb_sequence;
        /* Preserve the single word copy of all four item fields. */
        *(s32 *)&body->item = *(s32 *)item;
        src_coords = NODE_HEADER(actor)->position;
        dst_coords = object->position;
        dst_coords->x.w.i = src_coords->x.w.i;
        dst_coords->y.w.i = src_coords->y.w.i;
        coord_z = src_coords->z.w.i;
        dst_coords->z.w.i = coord_z;
        spawn_directed_and_scattered_particles(dst_coords->x.w.i, dst_coords->y.w.i, coord_z);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return object;
}
