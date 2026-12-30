#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/map/object_callback.h"
#include "town/map.h"

/* Set the node to run map triggers or retire, and arm each active entry to trigger its sound on approach. */
void replace_active_table_callbacks(TownObjectRecord *object, ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite) {
    TownRangeEntry *p;

    NODE_HEADER(object)->update_callback = run_map_triggers_or_retire;
    p = map_active_callbacks;
    if (p->callback != NULL) {
        do {
            p->callback = trigger_effect_when_in_range;
            p++;
        } while (p->callback != NULL);
    }
}
