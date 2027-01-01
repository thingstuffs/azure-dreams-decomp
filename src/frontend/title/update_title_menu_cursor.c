#include "slus.h"
#include "frontend/settings/controller_body.h"
#include "frontend/settings.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "sdk/abs.h"

/* Moves a cursor of the title menu in, keeps it beside the chosen item, and lets it leave after the choice. */
void update_title_menu_cursor(TitleMenuSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    TitleMenuBody *owner;
    s16 step;
    s32 x_velocity;
    s32 marker_x;
    s32 launch_velocity;
    s32 previous_y;

    owner = effect->owner;
    advance_sprite_animation_and_textures(sprite);
    if (owner->flags & TITLE_REMOVE_CHILDREN)
        effect->state = TITLE_MARK_REMOVED;

    step = effect->state;
    switch (step) {
    case TITLE_MARK_WAITS:
        return;

    case TITLE_MARK_FLIES_IN:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->velocity_x.v += effect->item_or_cursor_side != TITLE_CURSOR_RIGHT ? -0x10000 : 0x10000;
        position->velocity_y.v += WORLD_UNITS(1) / 2;
        if (position->velocity_x.v != 0)
            return;
        effect->state++;
        return;

    case TITLE_MARK_AT_ENTRY:
        marker_x = 232;
        if (effect->item_or_cursor_side != TITLE_CURSOR_RIGHT)
            marker_x = 88;
        position->x.w.i = marker_x;
        position->y.w.i = owner->selected_item * 16 + 168;
        if (owner->state != TITLE_CHOSEN)
            return;
        launch_velocity = -0x20000;
        if (effect->item_or_cursor_side != TITLE_CURSOR_RIGHT)
            launch_velocity = 0x20000;
        position->velocity_x.v = launch_velocity;
        position->velocity_y.v = WORLD_UNITS(-4);
        effect->state++;
        return;

    case TITLE_MARK_FLIES_OUT:
        previous_y = position->y.v;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        x_velocity = position->velocity_x.v;
        position->velocity_x.v = x_velocity + (x_velocity >> 3);
        if (abs(position->x.w.i) < 361)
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
