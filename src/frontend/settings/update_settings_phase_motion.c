#include "slus.h"
#include "frontend/settings/controller_body.h"
#include "frontend/settings.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "sdk/abs.h"

/* Moves a cursor of the title menu in, keeps it beside the chosen item, and lets it leave after the choice. */
void update_title_menu_cursor(TitleMenuSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    TitleMenuBody *owner;
    s16 step;
    s32 x_velocity;
    s32 horizontal_value;
    s32 previous_y;

    owner = effect->owner;
    advance_sprite_animation_and_textures(sprite);
    if (owner->flags & 1)
        effect->state = TITLE_MARK_REMOVED;

    step = effect->state;
    switch (step) {
    case TITLE_MARK_WAITS:
        return;

    case TITLE_MARK_FLIES_IN:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->velocity_x.v += effect->index != 0 ? -0x10000 : 0x10000;
        motion->velocity_y.v += WORLD_UNITS(1) / 2;
        if (motion->velocity_x.v != 0)
            return;
        effect->state++;
        return;

    case TITLE_MARK_AT_ENTRY:
        horizontal_value = 232;
        if (effect->index != 0)
            horizontal_value = 88;
        motion->x.w.i = horizontal_value;
        motion->y.w.i = owner->selected_item * 16 + 168;
        if (owner->state != TITLE_CHOSEN)
            return;
        horizontal_value = -0x20000;
        if (effect->index != 0)
            horizontal_value = 0x20000;
        motion->velocity_x.v = horizontal_value;
        motion->velocity_y.v = WORLD_UNITS(-4);
        effect->state++;
        return;

    case TITLE_MARK_FLIES_OUT:
        previous_y = motion->y.v;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        x_velocity = motion->velocity_x.v;
        motion->velocity_x.v = x_velocity + (x_velocity >> 3);
        if (abs(motion->x.w.i) < 361)
            return;
        effect->state = TITLE_MARK_REMOVED;
        return;

    case TITLE_MARK_REMOVED:
        NODE_MARK_REMOVE(effect);
        return;

    default:
        return;
    }
}
