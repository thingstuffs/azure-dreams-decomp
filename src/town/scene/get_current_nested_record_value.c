#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"

/* Return the integer part of the scene anchor's Z coordinate. */
s32 get_current_nested_record_value(void) {
    ObjectNodeHeader *anchor = town_scene_root->unk_24->scene_anchor;

    return anchor->position->z.w.i;
}
