#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

#include "town/system/sprite_animation_hold_and_frame_selection.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/system.h"
#include "shared/object_node_flags.h"

/* Runs the object's state callback and, unless it removed the object, sets the animation and mirroring for its
 * heading. */
void run_object_state_and_facing_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 entry_index;
    u16 flags;

    object->state_callback(object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        entry_index = quantize_heading_to_sector(object->heading, object->direction_count);
        if (object->direction_index != entry_index) {
            clear_animation_hold_and_select_sprite_frame(object, sprite, object->direction_animations[entry_index],
                                                         sprite->frame_index);
            object->direction_index = entry_index;
        }
        if (check_heading_needs_sprite_flip(object->heading, object->direction_count) != 0) {
            flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = flags;
        advance_sprite_unless_held(object, sprite, 0, 0);
    }
}
