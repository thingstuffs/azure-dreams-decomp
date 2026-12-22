#include "town/scene/choice_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/paired_scene_data.h"

#include "shared/object_node.h"

/* Returns the byte array selected by the variant. */
void *select_variant_data(struct TownObjectSet *unused_set, s32 entry_index, s32 variant) {
    if (variant != 1) {
        return variant_default_response;
    }
    return paired_scene_shared_choice_response;
}
