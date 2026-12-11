#include "common.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/mesh.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct S_81977B40_1 {
    u8 pad_00[0x4];
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    s16 unk_0A;
    u8 pad_0C[0x14];
    s32 unk_20;
    u8 pad_24[0x22];
    s16 unk_46;
    u8 pad_48[0x3A];
    s16 unk_82;
} S_81977B40_1;   /* base in create_particle_burst_effect */




/* Creates an object with 30 randomized entries spread across six angular directions. */
void create_particle_burst_effect(void *source_data)
{
    s32 entry_index;
    ObjectNodeHeader *object;
    ShadedVertexStripRecord *data;

    object = allocate_list_node(0x212, &scene_object_list_anchor.next);
    entry_index = 0;
    if (object != NULL) {
        object->update_callback = D_800251E8;
        data = NODE_BODY(object);
        data->unk_00 = ((S_81977B40_1 *)source_data)->unk_20;
        data->type = 0;
        data->index = 0;
        data->add = 0;
        do {
            data->radius[entry_index] = 0;
            data->angle[entry_index] = ((entry_index % 6) * 0x2AA) + (rand() % 33) - 0x10;
            data->height[entry_index] = (rand() % 9) - 4;
            entry_index++;
        } while (entry_index < 0x1E);
        register_node(object, D_80024D84);
    }
}
