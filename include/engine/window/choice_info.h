#ifndef ENGINE_WINDOW_CHOICE_INFO_H
#define ENGINE_WINDOW_CHOICE_INFO_H

#include "common.h"
#include "engine/window/cursor_source.h"

struct MessageWindow;

/* Body of the window overlay node create_window_overlay_object makes (node + 0x20; the same node class as the
 * window object and cursor bodies). Its handler slot runs scroll_window_y, then
 * select_menu_initializer_from_message_handler, which picks the menu initializer by the linked message
 * window's handler; the menu handlers after it move the cursor, confirm and hand back to the selector.
 * The creator links the script controller's message window at +0x74; the cursor initializers take the
 * source rectangle at the start of the body. */
typedef struct WindowOverlayBody {
    WindowCursorSource source;
    u8 pad_28[0x1C];
    u8 *parent; /* the window object body that made this overlay; index selects its state and finished bytes */
    u8 active;
    u8 pad_49;
    s16 index;
    u8 state;
    u8 cursor_index; /* the selected choice, also the state byte of the linked object at index 1; 0xFF ends it, bit 0x80 marks it confirmed */
    u8 pad_4E[2];
    u8 finished[2]; /* a linked object sets the byte at its index to 1 once the state byte at its index is 0xFF */
    u8 pad_52[0x12];
    u16 countdown;
    u8 pad_66[2];
    void (*handler)();
    u8 pad_6C[8];
    struct MessageWindow *message;
} WindowOverlayBody;

#endif
