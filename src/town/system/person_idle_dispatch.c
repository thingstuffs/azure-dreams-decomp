/* Dispatch idle town actors and clear their status before target updates. */

#include "common.h"
#include "town/system/person_idle_dispatch.h"
#include "engine/graphics.h"
#include "slus.h"
#include "town/system.h"




/* Calls the handler when the object status is zero. */

/* Advances the sprite animation only while the object's animation_hold is zero. */
void advance_sprite_unless_held(TownObjectRecord *object, struct SpriteFrameState *sprite, s32 unused_a, s32 unused_b) {
    if (object->animation_hold == 0) {
        advance_sprite_animation_and_textures(sprite);
    }
}


/* End the animation hold and select the sprite frame.
 * source is the address of a SpriteSourceEntry or, when the object has shared_animation, the number of a table. */
void clear_animation_hold_and_select_sprite_frame(TownObjectRecord *object, struct SpriteFrameState *sprite, void *source, s16 frame_index) {
    object->animation_hold = 0;
    if (object->shared_animation == 0) {
        select_record_entry_and_value(sprite, source, frame_index);
        return;
    } else {
        select_sprite_entry(sprite, (s32)source, frame_index); /* a shared animation passes its table number here */
    }
}
