#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"


#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/data.h"


/* Initialize the object callback and set its state value to negative ten in fixed point. */
void start_person_jump(TownObjectRecord *object, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, person_jump_start_entries);
    object->handler = &rise_until_apex_then_advance_position;
    motion->velocity_z.v = WORLD_UNITS(-10);
}
