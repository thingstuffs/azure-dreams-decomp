#include "common.h"
#include "engine/window/params.h"

#include "engine/message.h"
#include "engine/window/message.h"

/* Copy four fields, adding the source offsets to the first two. */
void copy_window_offset_rectangle(TEX_RECT *destination, MessageWindow *source) {
    destination->page.x = (s16) (source->texture_rect.x + source->x_offset);
    destination->page.y = (s16) (source->texture_rect.y + source->scroll_offset);
    destination->texture_size.width = (u16) source->width;
    destination->texture_size.height = (u16) source->height;
}
