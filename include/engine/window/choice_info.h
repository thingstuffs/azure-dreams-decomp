#ifndef ENGINE_WINDOW_CHOICE_INFO_H
#define ENGINE_WINDOW_CHOICE_INFO_H

#include "common.h"
#include "engine/window/cursor_source.h"
#include "engine/window/cursor_body.h"

struct MessageWindow;

enum {
    WINDOW_ADVANCE_CURSOR,
    WINDOW_CHOICE_CURSOR
};

/* The byte of the choice cursor in head.child_state of the overlay, while it is not WINDOW_PART_REMOVE */
enum WindowCursorState {
    WINDOW_CURSOR_SELECTION_MASK = 0x7F,
    WINDOW_CURSOR_CONFIRMED = 0x80 /* the cursor blinks */
};

/* Body of the window overlay node create_window_overlay_object makes (node + 0x20; the same node class as the
 * window object and cursor bodies). Its handler slot runs rotate_overlay_y_toward_zero, then
 * select_menu_initializer_from_message_handler, which picks the menu initializer by the linked message
 * window's handler; the menu handlers after it move the cursor, confirm and hand back to the selector. The choice
 * cursor's state byte holds the selection, bit 0x80 confirms it and 0xFF ends the cursor.
 * The creator links the script controller's message window at +0x74; the cursor initializers take the
 * overlay body itself. */
typedef struct WindowOverlayBody {
    WindowNodeHead head;
    u8 pad_60[4];
    s16 countdown;
    u8 pad_66[2];
    void (*handler)();
    u8 pad_6C[8];
    struct MessageWindow *message;
} WindowOverlayBody;

#endif
