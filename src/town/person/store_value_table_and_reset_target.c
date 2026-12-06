#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "records/Rec_D_80082E80.h"

#include "town/system/person_idle_dispatch.h"
#include "town/person/position.h"
#include "town/person.h"
#include "town/system.h"
 /* Slot contract: loading images do not establish one callee contract. */

/* Store the value table, apply the selected value to the target, and clear its status byte. */
void store_value_table_and_reset_target(TownObjectRecord *object, SpriteFrameState *target, s32 *value_table) {
    object->direction_animations = value_table;
    clear_object_status_and_dispatch_target(object, target, object->direction_animations[get_facing_sector(object->heading)], 0);
    target->frame_ticks = 0;
}
