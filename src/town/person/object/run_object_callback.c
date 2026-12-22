#include "common.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"

#include "town/system/person_idle_dispatch.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/system.h"
#include "shared/object_node_flags.h"

/* Run the object callback and update its selected entry and record flags when enabled. */
void run_object_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 entry_index;
    u16 flags;

    object->state_callback(object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        entry_index = quantize_heading_to_sector(object->heading, ((s16)(object->direction_count)));
        if (((s16)(object->direction_index)) != entry_index) {
            clear_object_status_and_dispatch_target(object, sprite, object->direction_animations[entry_index], sprite->frame_index);
            object->direction_index = entry_index;
        }
        if (check_heading_past_half_sector(object->heading, ((s16)(object->direction_count))) != 0) {
            flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = flags;
        advance_object_animation_when_idle(object, sprite, 0, 0);
    }
}
