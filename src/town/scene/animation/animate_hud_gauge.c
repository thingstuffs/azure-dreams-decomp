#include "common.h"
#include "town/scene/animation.h"
#include "town/scene.h"

/* Waits until the slot machine starts its reels (state 4), turns the sprite about X by 0x40 an update for ten
 * updates, then turns it back to zero by 0x18 an update. */
void animate_hud_gauge(SlotGaugeBody *gauge, s32 unused, SpriteFrameState *sprite) {
    s32 state;

    state = gauge->state;
    gauge->ticks = gauge->ticks - 1;
    switch (state) {
    case 0:
        if (gauge->machine->state == 4) {
            gauge->ticks = 10;
            gauge->state = gauge->state + 1;
        }
        break;
    case 1:
        sprite->angle_x = sprite->angle_x + 0x40;
        if (gauge->ticks <= 0) {
            gauge->state = gauge->state + 1;
        }
        break;
    case 2:
        sprite->angle_x = sprite->angle_x - 0x18;
        if (sprite->angle_x < 0x18U) {
            sprite->angle_x = 0;
            gauge->state = 0;
        }
        break;
    }
}
