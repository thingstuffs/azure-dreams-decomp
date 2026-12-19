#include "town/scene/choice_data.h"
#include "common.h"
#include "town/scene.h"

extern u8 D_800170C8[];
#include "shared/object_node.h"

/* Returns the byte array selected by the variant. */
void *select_variant_data(struct TownObjectSet *entry, s32 entry_index, s32 variant) {
    if (variant != 1) {
        return variant_default_response;
    }
    return D_800170C8;
}
