#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"
#include "town/data.h"

/* Starts the person's jump: the jump frames and an upward speed of 10. */
void start_person_jump(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, person_jump_start_entries);
    object->handler = &rise_until_apex_then_advance_position;
    position->velocity_z.v = WORLD_UNITS(-10);
}
