#include "frontend/settings/controller_body.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "frontend/settings.h"
#include "shared/object_flags.h"
/* Updates an object's movement, blinking, and removal flags from its animation state. */
void update_settings_effect_object(SettingsEffectObjectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    SettingsMenuBody *owner = effect->owner;

    if (owner->flags & 1)
        effect->state = 255;
    switch (effect->state) {
    case 0:
        break;
    case 1:
    {
        u16 ticks_left = --effect->ticks;
        if ((s16)ticks_left <= 0) {
            motion->x.v = motion->x.v + motion->velocity_x.v;
            motion->velocity_x.v -= 0x10000;
            if (motion->velocity_x.v == 0) {
                effect->ticks = 4;
                effect->state = 2;
            }
        }
    }
        break;
    case 2:
    {
        u16 ticks_left;
        motion->x.w.i = motion->x.w.i +
            ((160 - motion->x.w.i) >> 1);
        effect->ticks--;
        if ((s16)effect->ticks <= 0)
            effect->state = 16;
    }
        break;
    case 16:
        motion->x.w.i = 160;
        if (owner->state == 32) {
            if (owner->selected_item == effect->index)
                effect->state = 32;
            else {
                motion->velocity_x.v = -0x80000;
                effect->state = 33;
            }
        }
        break;
    case 32:
        if ((owner->counter >> 3) & 1)
            sprite->flags |= SPRITE_HIDDEN;
        else
            sprite->flags &= ~SPRITE_HIDDEN;
        break;
    case 33:
    {
        s32 position = motion->x.v;
        if (position <= 0x1FFFFFF) {
            motion->x.v = position + motion->velocity_x.v;
            motion->velocity_x.v += 0x20000;
        }
    }
        break;
    case 255:
    {
        NODE_MARK_REMOVE(effect);
    }
        break;
    }
}
