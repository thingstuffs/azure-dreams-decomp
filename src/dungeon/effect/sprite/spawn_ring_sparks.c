#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "shared/object_node.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "common.h"
#include "m2c_compat.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "sdk/libgte.h"

extern M2C_UNK D_80025528;

typedef struct S_81959E04_2 {
    RectangleCopy copy;
    u8 pad_08[0x28];
    s16 unk_30;
} S_81959E04_2;   /* info in spawn_ring_sparks */

/* Spawn a ring of 32 spark objects around (x, y, z), each with the velocity of its angle step. */
void *spawn_ring_sparks(s16 x, s16 y, s16 z) {
    ObjectPosition *part;
    ObjectNodeHeader *obj;
    s32 i;
    s32 scale;
    s32 sign_bits;
    S_81959E04_2 *info;

    i = 0;
    sign_bits = -0x800;
    scale = 0x20;
    do {
        obj = allocate_flagged_object_node(0x212);
        if (obj != NULL) {
            obj->update_callback = &D_80025528;
            register_node(obj, queue_linked_visible_rectangle_copies);
            part = obj->position;
            part->x.w.i = x;
            part->y.w.i = y;
            part->z.w.i = z;
            part->velocity_x.v = ((rcos(i * 0x80) & 0x800) ? (rcos(i * 0x80)
                | sign_bits) : (rcos(i * 0x80) & 0x7FF)) << 0xB;
            part->velocity_y.v = ((rsin(i * 0x80) & 0x800) ? (rsin(i * 0x80)
                | sign_bits) : (rsin(i * 0x80) & 0x7FF)) << 0xB;
            part->velocity_z.v = 0xFFFE0000;
            info = NODE_BODY(obj);
            info->copy.width = scale;
            info->copy.height = scale;
            info->copy.delta_x = 1;
            info->copy.delta_y = 0;
            info->unk_30 = scale;
        }
        i += 1;
    } while (i < 0x20);
    return obj;
}
