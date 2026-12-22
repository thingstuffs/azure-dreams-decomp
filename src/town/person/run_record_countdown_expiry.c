#include "common.h"
#include "town/person/actor_data_references_g00663.h"
#include "town/person.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"


/* Decrement the record's countdown and run its expiry handlers when it reaches zero. */
void run_record_countdown_expiry(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        set_linked_data_pointers_variant_1(object, position, sprite);
        create_owner_following_sprite(object);
        apply_object_setup_and_update(object, position, sprite);
    }
}
