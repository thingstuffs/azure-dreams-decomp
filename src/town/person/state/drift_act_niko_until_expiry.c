#include "script_symbols.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "engine/object.h"
#include "town/person/object.h"
#include "town/person/state.h"
#include "town/scene/object.h"

#include "town/scene/object/unlink_scene_list_node_api.h"                      /* extern */

/* Adjust the state values and trigger completion when the object's countdown expires. */
void drift_act_nico_until_expiry(TownObjectRecord *object, ObjectPosition *position) {
    u16 remainingTicks;

    position->x.v = (s32) (position->x.v - 0x3333);
    position->y.v = (s32) (position->y.v + 0x40000);
    remainingTicks = object->timer - 1;
    object->timer = remainingTicks;
    if ((remainingTicks << 0x10) <= 0) {
        set_resident_bitmap_bit(F_act_niko);
        unlink_scene_list_node(object);
        clear_object_slot_and_mark_removed(object);
    }
}
