#include "common.h"

#include "engine/window.h"
#include "slus.h"

/* Advances sprite animation when unlink_window_part_when_asked returns zero. */
void update_cursor_callback(WindowCursorBody *cursor, ObjectPosition *position, SpriteFrameState *sprite) {
    if (unlink_window_part_when_asked(&cursor->head) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }
}
