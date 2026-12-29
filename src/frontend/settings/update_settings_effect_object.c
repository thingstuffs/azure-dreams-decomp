#include "frontend/settings/controller_body.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "frontend/settings.h"
#include "shared/object_flags.h"
/* Slides a menu item in from the left; the chosen item blinks, the other two leave. */
void update_title_menu_item(TitleMenuSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    TitleMenuBody *owner = effect->owner;

    if (owner->flags & TITLE_REMOVE_CHILDREN)
        effect->state = TITLE_ENTRY_REMOVED;
    switch (effect->state) {
    case TITLE_ENTRY_WAITS:
        break;
    case TITLE_ENTRY_SLIDES:
    {
        u16 ticks_left = --effect->ticks;
        if ((s16)ticks_left <= 0) {
            motion->x.v = motion->x.v + motion->velocity_x.v;
            motion->velocity_x.v -= WORLD_UNITS(1);
            if (motion->velocity_x.v == 0) {
                effect->ticks = 4;
                effect->state = TITLE_ENTRY_CENTERS;
            }
        }
    }
        break;
    case TITLE_ENTRY_CENTERS:
    {
        motion->x.w.i = motion->x.w.i +
            ((160 - motion->x.w.i) >> 1);
        effect->ticks--;
        if (effect->ticks <= 0)
            effect->state = TITLE_ENTRY_STANDS;
    }
        break;
    case TITLE_ENTRY_STANDS:
        motion->x.w.i = 160;
        if (owner->state == TITLE_CHOSEN) {
            if (owner->selected_item == effect->index)
                effect->state = TITLE_ENTRY_BLINKS;
            else {
                motion->velocity_x.v = WORLD_UNITS(-8);
                effect->state = TITLE_ENTRY_LEAVES;
            }
        }
        break;
    case TITLE_ENTRY_BLINKS:
        if ((owner->counter >> 3) & 1)
            sprite->flags |= SPRITE_HIDDEN;
        else
            sprite->flags &= ~SPRITE_HIDDEN;
        break;
    case TITLE_ENTRY_LEAVES:
    {
        s32 position = motion->x.v;
        if (position <= 0x1FFFFFF) {
            motion->x.v = position + motion->velocity_x.v;
            motion->velocity_x.v += WORLD_UNITS(2);
        }
    }
        break;
    case TITLE_ENTRY_REMOVED:
    {
        NODE_MARK_REMOVE(effect);
    }
        break;
    }
}
