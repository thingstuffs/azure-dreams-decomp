#ifndef ENGINE_WINDOW_CURSOR_BODY_H
#define ENGINE_WINDOW_CURSOR_BODY_H
#include "common.h"
#include "records/Rec_D_80081FDC.h"
#include "engine/object/runtime_linked_node.h"
struct WindowOverlayBody;
struct ScriptController;
struct WindowDrawDescriptor;
struct MessageWindowImage;

/* Body prefix of every node drawn by draw_linked_sprite_nodes (the six 0x11 window and cursor constructors and
 * the two town-map object initializers): its first word selects the model, the transform record made by
 * init_unit_scale_record, and its third word is 0 or the node's extra drawer, which the walker calls with the
 * node body. */
typedef struct WindowRenderPrefix {
    Rec_D_80081FDC *model;
    struct MessageWindowImage *image;
    void (*draw_callback)(struct WindowDrawDescriptor *);
} WindowRenderPrefix;

/* Body prefix shared by the cursor constructors (node + 0x20 of a window-list node); the cursor's sprite is
 * the node's SpriteFrameState, which the update callbacks receive as their third argument. */
typedef struct WindowCursorBody {
    WindowRenderPrefix render;
    u8 pad_0C[0x38];
    struct WindowOverlayBody *overlay;
    u8 enabled; /* nonzero while the cursor is live; unlink_cursor_when_finished tests it before checking the parent entry state */
    u8 pad_49;
    s16 cursor_offset;
    u8 pad_4C[8];
    RuntimeLinkedNode owner_link;
    u8 pad_60[4];
    u16 blink_frame;
    s16 variant_offset;
} WindowCursorBody;

/* Body of the window object create_window_object makes (the same node class as the cursor bodies: render prefix
 * first). Its handler slot runs the opening sequence init_window_object, scroll_window_x, scroll_window_x_down_to_zero,
 * await_window_signal, wait_both_window_flags, then advance_window_close_counter and cleanup_window_object; the handlers
 * take this body and some pass on one more argument, so the slot has no parameter list. The controller word at
 * +0x74 is the script controller whose first byte await_window_signal tests. */
typedef struct WindowObjectBody {
    WindowRenderPrefix render;
    u8 pad_0C[0x40];
    u8 child_state[2]; /* attached message window, then menu overlay */
    u8 pad_4E[2];
    u8 finished[2] __attribute__((aligned(2))); /* two flag bytes (+0x50, +0x51), each set when a linked object finishes; wait_both_window_flags tests both together */
    u8 pad_52[2];
    RuntimeLinkedNode owner_link; /* prepend_embedded_object_node links the body into its controller's object list here */
    u8 pad_60[8];
    void (*handler)();
    u8 pad_6C[8];
    struct ScriptController *controller;
} WindowObjectBody;
#endif
