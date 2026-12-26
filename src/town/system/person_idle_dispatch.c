/* Dispatch idle town actors and clear their status before target updates. */

#include "common.h"
#include "town/system/person_idle_dispatch.h"
#include "engine/graphics.h"
#include "slus.h"
#include "town/system.h"




/* Calls the handler when the object status is zero. */

/* Advances the supplied sprite animation only when the object halfword at offset 0x92 is zero. */
void advance_object_animation_when_idle(TownObjectRecord *object, struct SpriteFrameState *sprite, s32 unused_a, s32 unused_b) {
    if (object->animation_hold == 0) {
        advance_sprite_animation_and_textures(sprite);
    }
}


/* Clear the object status byte and dispatch the target update using its mode byte.
 * source is the address of a SpriteSourceEntry or, when the object has shared_animation, the number of a table. */
void clear_object_status_and_dispatch_target(TownObjectRecord *object, struct SpriteFrameState *sprite, void *source, s16 frame_index) {
    object->animation_hold = 0;
    if (object->shared_animation == 0) {
        select_record_entry_and_value(sprite, source, frame_index);
        return;
    } else {
        select_sprite_entry(sprite, (s32)source, frame_index); /* a shared animation passes its table number here */
    }
}
