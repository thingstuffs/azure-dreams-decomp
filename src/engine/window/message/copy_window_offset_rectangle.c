#include "common.h"
#include "engine/window/params.h"

#include "engine/message.h"
#include "engine/window/message.h"

/* Copy four fields, adding the source offsets to the first two. */
void copy_window_offset_rectangle(TEX_RECT *destination, MessageWindow *window) {
    destination->page.x = window->texture_rect.x + window->x_offset;
    destination->page.y = window->texture_rect.y + window->scroll_offset;
    destination->texture_size.width = window->width;
    destination->texture_size.height = window->height;
}
