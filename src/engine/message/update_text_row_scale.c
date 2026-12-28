#include "engine/message.h"
#include "slus/data.h"

/* Set the number of text rows for this mode and their total height. */
void set_message_row_count_and_height(ScriptController *controller, u8 unused_scale) {
    MessageWindow *window = &controller->window;

    window->row_count = message_mode_row_counts[controller->window_mode];
    window->height = message_row_heights[window->spacing] * window->row_count;
}
