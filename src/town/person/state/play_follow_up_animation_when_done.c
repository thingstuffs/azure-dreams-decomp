#include "common.h"
#include "shared/sprite_frame_state.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/state_updates.h"
#include "town/person/state.h"
#include "town/person/object.h"

/* Once the animation is done, start flag_bits_reset_heading_entries and call schedule_handler_restore_after_animation. */
void play_follow_up_animation_when_done(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        set_direction_animations(object, sprite, flag_bits_reset_heading_entries);
        schedule_handler_restore_after_animation(object, position, sprite);
    }
}
