#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/item_menu.h"
#include "slus/data.h"
#include "engine/effect.h"

/* Fades a menu part's colour toward gray, restoring the template on arrival or optionally hiding the part
 * once it is gray. */
void fade_color_to_gray(ItemMenuPart *part, s32 stop_at_gray) {
    if (part->handler == NULL) {
        return;
    }

    if (((&part->position->color)->word << 8) != COLOR_NEUTRAL_SHIFTED) {
        part->position->color.c.r -= 0x10;
        part->position->color.c.g -= 0x10;
        part->position->color.c.b -= 0x10;

        if ((part->position->color.word << 8) == COLOR_NEUTRAL_SHIFTED) {
            part->position->color.word = shared_primitive_color.word;
        }
        return;
    }

    if (stop_at_gray != 0) {
        part->handler = NULL;
    }
}
