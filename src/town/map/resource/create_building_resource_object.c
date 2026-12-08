#include "shared/object_node.h"
#include "common.h"
#include "town/map/resource.h"
#include "town/map.h"



typedef struct S_800B8170_0 {
    u8 pad_00[0x10];
    s32 * unk_10;
    u8 pad_14[0xC];
    s16 unk_20;
    s16 unk_22;
} S_800B8170_0;

/* Allocate an object, set its data pointer, and clear its two halfword fields. */
void create_building_resource_object(void) {
    S_800B8170_0 *object;

    object = (S_800B8170_0 *)allocate_flagged_object_node(0);
    if (object != 0) {
        object->unk_10 = advance_building_texture_and_palette;
        object->unk_20 = 0;
        object->unk_22 = 0;
    }
}
