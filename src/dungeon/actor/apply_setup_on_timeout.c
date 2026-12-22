#include "common.h"
#include "shared/town_object.h"
#include "dungeon/actor.h"

#include "town/person/object.h"
#include "town/person.h"

/* The timeout forwards the dispatch position and sprite in the incoming registers. */
void apply_setup_on_timeout_variant_3(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
    }
}
