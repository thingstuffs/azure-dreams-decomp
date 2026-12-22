#include "common.h"
#include "sdk/libgte.h"
#include "town/menu.h"
#include "shared/sprite_frame_state.h"
#include "town/menu/effect.h"






/* Update opposing scale offsets until the countdown ends, then restore unit scale. */
void update_opposing_scale_effect(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_3) {
    u16 ticks_left;
    s32 scale_wave;
    s32 scale_offset;
    s32 rounded_wave;

    ticks_left = --object->timer;
    if ((s16) ticks_left <= 0) {
        sprite->scale_x = sprite->scale_y = 0x1000;
        initialize_randomized_scale_timer(object, position, sprite);
        return;
    }
    scale_wave = rsin((s16) ticks_left * 0xBA);
    scale_offset = scale_wave >> 2;
    if (scale_wave < 0) {
        scale_offset = (s32) (scale_wave + 3) >> 2;
    }
    sprite->scale_x = 0x1000 - scale_offset;
    rounded_wave = rsin( object->timer * 0xBA);
    sprite->scale_y = (rounded_wave / 4) + 0x1000;
}
