#ifndef ENGINE_WINDOW_CHOICE_INFO_H
#define ENGINE_WINDOW_CHOICE_INFO_H

#include "common.h"
#include "engine/window/cursor_source.h"

struct MessageWindow;

enum {
    WINDOW_ADVANCE_CURSOR,
    WINDOW_CHOICE_CURSOR
};

/* Body of the window overlay node create_window_overlay_object makes (node + 0x20; the same node class as the
 * window object and cursor bodies). Its handler slot runs scroll_window_y, then
 * select_menu_initializer_from_message_handler, which picks the menu initializer by the linked message
 * window's handler; the menu handlers after it move the cursor, confirm and hand back to the selector.
 * The creator links the script controller's message window at +0x74; the cursor initializers take the
 * source rectangle at the start of the body. */
typedef struct WindowOverlayBody {
    DRAW_DESC draw;
    WindowObjectBody *parent; /* the window object body that made this overlay; index selects its state and finished bytes */
    u8 active;
    u8 pad_49;
    s16 index;
    u8 cursor_state[2]; /* the choice cursor holds the selection, bit 0x80 confirms it and 0xFF ends it */
    u8 pad_4E[2];
    u8 finished[2]; /* a linked object sets the byte at its index to 1 once the state byte at its index is 0xFF */
    u8 pad_52[2];
    RuntimeLinkedNode owner_link;
    u8 pad_60[4];
    u16 countdown;
    u8 pad_66[2];
    void (*handler)();
    u8 pad_6C[8];
    struct MessageWindow *message;
} WindowOverlayBody;

#endif
