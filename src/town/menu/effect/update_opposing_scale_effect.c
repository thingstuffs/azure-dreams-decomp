#include "common.h"
#include "sdk/libgte.h"
#include "town/menu.h"
#include "shared/sprite_frame_state.h"
#include "town/menu/effect.h"

/* Update opposing scale offsets until the countdown ends, then restore unit scale. */
void update_opposing_scale_effect(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                  s32 unused_3) {
    s16 ticks_left;
    s32 scale_wave;
    s32 scale_offset;
    s32 y_wave;

    ticks_left = --object->timer;
    if (ticks_left <= 0) {
        sprite->scale_x = sprite->scale_y = ONE;
        init_randomized_scale_timer(object, position, sprite);
        return;
    }
    scale_wave = rsin(ticks_left * 0xBA);
    scale_offset = scale_wave >> 2;
    if (scale_wave < 0) {
        scale_offset = (scale_wave + 3) >> 2;
    }
    sprite->scale_x = ONE - scale_offset;
    y_wave = rsin(object->timer * 0xBA);
    sprite->scale_y = (y_wave / 4) + 0x1000;
}
