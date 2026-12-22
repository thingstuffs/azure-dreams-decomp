#include "common.h"

#include "engine/effect.h"

// Increase the sprite's vertical scale by 0x400, clamping at 0x1000 and advancing the step when reached.
void ramp_fade_up_fast(FadeManagerBody *manager, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    sprite->scale_y += 0x400;
    if ((sprite->scale_y & 0xffff) < 0x1000) {
        return;
    }
    sprite->scale_y = 0x1000;
    manager->step = ramp_fade_up_slow;
}
