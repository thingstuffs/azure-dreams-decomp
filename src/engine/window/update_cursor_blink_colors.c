#include "engine/window/choice_info.h"
#include "engine/window/cursor_body.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/window.h"
#include "slus/data.h"


/* Updates the current entry's output value and applies its blink color. */
void update_cursor_blink_colors(WindowCursorBody *cursor, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 entry_flags;

    if (unlink_cursor_when_finished(&cursor->render) != 0) {
        return;
    }

    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_0, cursor_texture_descriptor_0);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_1, cursor_texture_descriptor_1);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_2, cursor_texture_descriptor_2);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_3, cursor_texture_descriptor_3);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_4, cursor_texture_descriptor_4);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, cursor_texture_template_5, cursor_texture_descriptor_5);

    entry_flags = cursor->overlay->cursor_state[cursor->cursor_offset];
    if (entry_flags & 0x80) {
        s32 t;
        cursor->blink_frame++;
        t = cursor->blink_frame;
        if (t & 1) {
            sprite->color.word = 0xC0C0C0;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = 0xC0C0C0;
    }

    sprite->source =
        cursor_blink_variant_values[(entry_flags & 0x7F) + cursor->variant_offset];
}
