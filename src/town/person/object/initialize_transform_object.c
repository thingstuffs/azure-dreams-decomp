#include "town/person/slot_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "town/data.h"

/* Use the variant as the slot, select the callback by state index and install retire_person_or_run_state_callback. */
void init_transform_object(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(object)->update_callback = retire_person_or_run_state_callback;
    object->slot = object->variant;
    object->state_callback = transform_object_state_callbacks[((u8)(object->state_index))];
}
