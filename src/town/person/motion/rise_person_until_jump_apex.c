#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/person/motion.h"
#include "town/player.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"

/* Advances Z under gravity and, once the Z velocity is no longer negative, switches animation and handler. */
void rise_person_until_jump_apex(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        set_direction_animations((object), sprite, object->descriptor->entries[8]);
        object->handler = &fall_person_until_landing;
    }
}
