#include "script_symbols.h"
#include "common.h"
#include "shared/town_object.h"
#include "engine/object.h"
#include "town/person/object.h"
#include "town/person/state.h"
#include "town/scene/object.h"

#include "town/system/collision/unlink_scene_list_node.h"
#include "town/scene/list_setup.h"

/* Moves Nico away until the countdown ends, then sets F_act_niko and removes the person. */
void drift_act_nico_until_expiry(TownObjectRecord *object, ObjectPosition *position) {
    position->x.v -= 0x3333;
    position->y.v += WORLD_UNITS(4);
    object->timer--;
    if (object->timer <= 0) {
        set_resident_bitmap_bit(F_act_niko);
        unlink_scene_list_node(&object->collider.head);
        clear_object_slot_and_mark_removed(object);
    }
}
