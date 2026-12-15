#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/player/coordinates.h"
#include "town/player.h"

/* Copy three 16-bit components from the scene anchor position to the output. */
void copy_scene_payload_position(void *output) {
    ObjectNodeHeader *anchor = town_scene_root->unk_24->scene_anchor;
    ObjectPosition *source_record;
    u16 *components;

    components = output;
    source_record = anchor->position;
    components[0] = source_record->x.w.i;
    components[1] = source_record->y.w.i;
    components[2] = source_record->z.w.i;
}
