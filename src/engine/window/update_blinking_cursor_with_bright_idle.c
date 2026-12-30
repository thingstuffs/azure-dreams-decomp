#include "engine/window/choice_info.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/window.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "slus/blinking_cursor_data.h"

/* Adjust three cursor textures for the window and select the cursor sprite. Keep it bright until confirmed, then
 * alternate bright and black. */
void update_blinking_cursor_with_bright_idle(WindowCursorBody *cursor, ObjectPosition *unused_position,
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
    if ((cursor_state & WINDOW_CURSOR_CONFIRMED) != 0) {
        s32 frame;

        cursor->blink_frame++;
        frame = cursor->blink_frame;
        if ((frame & 1) != 0) {
            sprite->color.word = COLOR_BRIGHT_GRAY;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = COLOR_BRIGHT_GRAY;
    }

    sprite->source = blinking_cursor_sprite_sources[(cursor_state & WINDOW_CURSOR_SELECTION_MASK) +
                                                    cursor->variant_offset];
}
