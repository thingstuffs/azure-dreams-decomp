#include "town/person/object_setup.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/person/state.h"


#include "shared/object_node.h"

// Process the flagged event, clear the object's indexed flag, and reset its state pointer.
void initialize_object_on_input_flags(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        initialize_object_entries(object, sprite, input_flag_object_heading_entries);
        object_index_slots[object->slot].motion_id = 0;
        object->handler = dispatch_status_triggered_handler;
    }
}
