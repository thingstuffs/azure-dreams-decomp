#include "common.h"
#include "shared/town_object.h"
#include "town/person/current_transform_object_data.h"
#include "town/person.h"
#include "town/scene.h"

#include "town/system/collision/collider_overlap_tests.h"

/* Links the object's collider with the bounds for its state index, sets it to mode 1 and makes
 * reset_matching_transform_object its state callback. */
void initialize_person_transform(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    init_secondary_list_record(&object->collider.head, position, person_transform_defaults[(u8)object->state_index]);
    object->collider.head.mode = COLLIDER_SCRIPT;
    object->state_callback = reset_matching_transform_object;
}
