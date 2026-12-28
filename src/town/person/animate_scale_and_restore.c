#include "common.h"
#include "shared/town_object.h"
#include "sdk/libgte.h"
#include "town/person.h"
#include "town/person/object.h"


/* Advance the scale animation countdown and restore normal scale when it ends. */
void animate_scale_and_restore(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 frames_left;
    s32 shrink_value;
    s32 grow_value;
    s32 shrink_amount;

    frames_left = --object->timer;
    if (frames_left <= 0) {
        sprite->scale_x = sprite->scale_y = ONE;
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }
    shrink_value = rsin(frames_left * 0x199);
    shrink_amount = (shrink_value / 4);
    sprite->scale_x = ONE - shrink_amount;
    grow_value = rsin(object->timer * 0x199);
    sprite->scale_y = (grow_value / 4) + 0x1000;
}
