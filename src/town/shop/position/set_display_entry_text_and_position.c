#include "common.h"
#include "engine/util.h"
#include "slus.h"
#include "town/shop/position.h"

/* Replace the entry's label with new text, move it to x, y and set its position type to 2. */
void set_display_entry_text_and_position(ItemMenuPart *part, const char *text, s32 text_style, s16 x, s32 y) {
    SpritePartTexture *old_text;

    old_text = part->handler;
    if (old_text != NULL) {
        flag_optional_object_for_removal(old_text);
        part->handler = NULL;
    }
    part->position->x = x;
    part->position->y = y;
    part->handler = create_label_glyph_entries(text, text_style);
    part->position->type = MENU_PART_LABEL_GLYPHS;
}
