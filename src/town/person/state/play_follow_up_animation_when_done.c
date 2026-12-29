#include "common.h"
#include "shared/sprite_frame_state.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/state_updates.h"
#include "town/person/state.h"
#include "town/person/object.h"

/* Once the animation is done, start flag_bits_reset_heading_entries and call clear_record_indexed_byte. */
void play_follow_up_animation_when_done(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        set_direction_animations(object, sprite, flag_bits_reset_heading_entries);
        clear_record_indexed_byte(object, position, sprite);
    }
}
