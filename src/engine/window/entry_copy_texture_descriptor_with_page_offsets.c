#include "engine/window/choice_info.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/window.h"
#include "slus/blinking_cursor_data.h"

/* Updates lookup data and selects the current entry's table value and blinking color. */
void update_blinking_cursor_with_dark_idle(WindowCursorBody *cursor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 entry;

    if (unlink_cursor_when_finished(&cursor->render) != 0) {
        return;
    }

    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_0, &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_1, &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_2, &blinking_cursor_texture_descriptor_2.part);

    entry = cursor->overlay->cursor_state[cursor->cursor_offset];
    if (entry & 0x80) {
        s32 count;

        cursor->blink_frame++;
        count = cursor->blink_frame;
        if (count & 1) {
            sprite->color.word = 0xC0C0C0;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = 0;
    }

    sprite->source = texture_descriptor_variant_values[((entry & 0x7F) + cursor->variant_offset)];
}
