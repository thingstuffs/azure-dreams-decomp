#include "common.h"
#include "shared/town_object.h"
#include "town/person/current_transform_object_data.h"
#include "town/person.h"
#include "town/scene.h"

#include "town/scene/active_object_overlap_g00529.h"

/* Initialize the object with its indexed resource and set its flag and data pointer. */
void initialize_person_transform(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused) {
    /* The transform uses the start of its body as the secondary list link. */
    init_secondary_list_record((TownMotionListNode *)object, position, person_transform_defaults[(u8)object->state_index]);
    object->collider.head.mode = 1;
    object->state_callback = D_800C283C;
}
