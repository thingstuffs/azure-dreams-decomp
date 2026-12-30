#include "town/person/object_setup.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/person/state.h"

#include "shared/object_node.h"

// Once the animation is done, loads the next one, clears the motion ID and hands over to restore_handler_when_animation_done.
void switch_to_next_animation_when_done(TownObjectRecord *object, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        set_direction_animations(object, sprite, input_flag_object_heading_entries);
        object_index_slots[object->slot].motion_id = 0;
        object->handler = restore_handler_when_animation_done;
    }
}
