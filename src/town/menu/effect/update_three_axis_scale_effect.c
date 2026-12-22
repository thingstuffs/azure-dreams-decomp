#include "common.h"
#include "sdk/libgte.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/menu/effect.h"
#include "town/menu/effect_callbacks_api.h"

/* Update the countdown-driven scale effect and clear it when the countdown expires. */
void update_three_axis_scale_effect(TownObjectRecord *object, s32 unused_1, s32 unused_2, SpriteFrameState *sprite) {
    s32 z_wave;
    s32 x_wave;
    s32 y_wave;
    s32 z_offset;
    u16 ticks_left;

    ticks_left = --object->timer;
    if ((s16) ticks_left <= 0) {
        sprite->scale_x = sprite->scale_y = 0x1000;
        object->state_callback = 0;
        return;
    }
    x_wave = rsin((s16) ticks_left * 0xCC);
    sprite->scale_x = (x_wave / 8) + 0x1000;
    y_wave = rsin(object->timer * 0xCC);
    sprite->scale_y = (y_wave / 8) + 0x1000;
    z_wave = rsin(object->timer * 0xCC);
    z_offset = z_wave >> 3;
    if (z_wave < 0) {
        z_offset = (s32) (z_wave + 7) >> 3;
    }
    sprite->offset_x = 0x1000 - z_offset;
}
