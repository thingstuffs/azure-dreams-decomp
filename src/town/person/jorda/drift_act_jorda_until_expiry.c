#include "script_symbols.h"
#include "common.h"
#include "shared/town_object.h"
#include "engine/object.h"
#include "town/person/object.h"
#include "town/person/state.h"
#include "town/scene/object.h"

#include "town/system/collision/unlink_scene_list_node.h"
#include "town/scene/list_setup.h"

/* Move toward smaller X and larger Y each tick. On expiry set F_act_yoda, unlink the person and mark them for
 * removal. */
void drift_act_jorda_until_expiry(TownObjectRecord *object, ObjectPosition *position) {
    position->x.v += -0x15555;
    position->y.v += WORLD_UNITS(4);
    object->timer--;
    if (object->timer <= 0) {
        set_resident_bitmap_bit(F_act_yoda);
        unlink_scene_list_node(&object->collider.head);
        clear_object_slot_and_mark_removed(object);
    }
}
