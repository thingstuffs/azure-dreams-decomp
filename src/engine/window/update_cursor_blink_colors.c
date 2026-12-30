#include "engine/window/choice_info.h"
#include "engine/window/cursor_body.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/window.h"
#include "slus/data.h"

/* Refresh the six cursor textures and select the sprite for the choice. Keep it bright until confirmation, then
 * blink. */
void update_cursor_blink_colors(WindowCursorBody *cursor, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 entry_flags;

    if (unlink_window_part_when_asked(&cursor->head) != 0) {
        return;
    }

    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_0,
                                              cursor_texture_descriptor_0);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_1,
                                              cursor_texture_descriptor_1);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_2,
                                              cursor_texture_descriptor_2);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_3,
                                              cursor_texture_descriptor_3);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_4,
                                              cursor_texture_descriptor_4);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_5,
                                              cursor_texture_descriptor_5);

    entry_flags = cursor->head.parent->child_state[cursor->head.index];
    if (entry_flags & WINDOW_CURSOR_CONFIRMED) {
        s32 t;
        cursor->blink_frame++;
        t = cursor->blink_frame;
        if (t & 1) {
            sprite->color.word = COLOR_BRIGHT_GRAY;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = COLOR_BRIGHT_GRAY;
    }

    sprite->source =
        cursor_variant_sprite_sources[(entry_flags & WINDOW_CURSOR_SELECTION_MASK) + cursor->variant_offset];
}
