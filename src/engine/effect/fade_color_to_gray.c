#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/item_menu.h"
#include "slus/data.h"

/* Fades a menu part's colour toward gray, restoring the template on arrival or optionally hiding the part
 * once it is gray. */
void fade_color_to_gray(ItemMenuPart *part, s32 stop_at_gray)
{
    SpriteColor *color;

    if (part->handler == 0) {
        return;
    }

    color = &part->position->color;
    if ((color->unsigned_word << 8) != 0x80808000) {
        part->position->color.c.r -= 0x10;
        part->position->color.c.g -= 0x10;
        part->position->color.c.b -= 0x10;

        if ((part->position->color.unsigned_word << 8) == 0x80808000) {
            part->position->color.unsigned_word = shared_primitive_color.word;
        }
        return;
    }

    if (stop_at_gray != 0) {
        part->handler = 0;
    }
}
