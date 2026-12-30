#include "engine/window/choice_info.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/window.h"
#include "slus/blinking_cursor_data.h"

/* Refresh the cursor textures, select the sprite for the current choice and blink only after confirmation. */
void update_blinking_cursor_with_dark_idle(WindowCursorBody *cursor, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    u8 cursor_state;

    if (unlink_window_part_when_asked(&cursor->head) != 0) {
        return;
    }

    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_0,
                                              &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_1,
                                              &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_2,
                                              &blinking_cursor_texture_descriptor_2.part);

    cursor_state = cursor->head.parent->child_state[cursor->head.index];
    if (cursor_state & WINDOW_CURSOR_CONFIRMED) {
        s32 count;

        cursor->blink_frame++;
        count = cursor->blink_frame;
        if (count & 1) {
            sprite->color.word = COLOR_BRIGHT_GRAY;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = 0;
    }

    sprite->source =
        blinking_cursor_sprite_sources[((cursor_state & WINDOW_CURSOR_SELECTION_MASK) + cursor->variant_offset)];
}
