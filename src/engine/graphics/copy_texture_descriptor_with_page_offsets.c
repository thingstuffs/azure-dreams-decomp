#include "engine/window/choice_info.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/window.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "slus/blinking_cursor_data.h"


/* Updates three data tables and selects an output value and flashing intensity. */
void update_blinking_cursor_with_bright_idle(WindowCursorBody *cursor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 flags;

    if (unlink_cursor_when_finished(&cursor->render) != 0) {
        return;
    }

    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_0, &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_1, &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&cursor->overlay->draw.textured, &blinking_cursor_texture_template_2, &blinking_cursor_texture_descriptor_2.part);

    flags = cursor->overlay->cursor_state[cursor->cursor_offset];
    if ((flags & 0x80) != 0) {
        s32 frame;

        cursor->blink_frame++;
        frame = cursor->blink_frame;
        if ((frame & 1) != 0) {
            sprite->color.word = 0xC0C0C0;
        } else {
            sprite->color.word = 0;
        }
    } else {
        sprite->color.word = 0xC0C0C0;
    }

    sprite->source = texture_descriptor_variant_values[(flags & 0x7F) + cursor->variant_offset];
}
