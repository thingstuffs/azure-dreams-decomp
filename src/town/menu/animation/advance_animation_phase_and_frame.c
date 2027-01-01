#include "common.h"
#include "town/menu/motion.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "town/menu/animation.h"
#include "town/map/display_offset_data.h"

/* Advances the strip's scroll, angle, frame and shade; the scroll speeds up once the watched actor takes flight. */
void update_animated_strip_display(MenuAnimationPhaseObject *anim, ObjectPosition *unused_position) {
    s32 next_offset;
    s16 offset;
    TownObjectRecord *watched;

    switch (anim->transition) {
    case STRIP_SCROLL_STEADY:
        if (anim->resource_index == STRIP_WAVE_ADD) {
            next_offset = (s16)(anim->strip_z_offset + 0x1BC0);
            anim->strip_angle += 2;
            next_offset %= 0x1C00;
            anim->strip_z_offset = next_offset;
        } else {
            next_offset = (s16)(anim->strip_z_offset + 0x1B71);
            anim->strip_angle += 1;
            next_offset %= 0x1C00;
            anim->strip_z_offset = next_offset;
        }
        anim->frame++;
        watched = NODE_BODY(town_menu_watched_actor);
        if (watched->handler == &update_person_flight) {
            anim->transition = STRIP_SCROLL_ACCELERATE;
        }
        break;
    case STRIP_SCROLL_ACCELERATE:
        offset = town_strip_display_offset_y;
        if (offset < -0x1FFF) {
            town_strip_display_offset_y = -0x2000;
        } else {
            anim->display_y_delta -= 0x20;
            offset = town_strip_display_offset_y + anim->display_y_delta;
            town_strip_display_offset_y = offset;
            if (offset < -0x1FFF) {
                town_strip_display_offset_y = -0x2000;
            }
        }
        if (anim->strip_scroll_step < 0x200) {
            anim->strip_scroll_step += 0x20;
        }
        if (anim->resource_index == STRIP_WAVE_ADD) {
            next_offset = (s16)(anim->strip_z_offset + 0x1C00 - anim->strip_scroll_step);
            anim->strip_angle += 2;
            next_offset %= 0x1C00;
            anim->strip_z_offset = next_offset;
        } else {
            next_offset = (s16)(anim->strip_z_offset + 0x1C00 - anim->strip_scroll_step * 2);
            anim->strip_angle += 1;
            next_offset %= 0x1C00;
            anim->strip_z_offset = next_offset;
        }
        anim->frame++;
        break;
    }

    anim->base_shade = (s16)anim->strip_z_offset / 0x200 + 0x10;
}
