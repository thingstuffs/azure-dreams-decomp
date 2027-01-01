#ifndef ENGINE_WINDOW_CURSOR_BODY_H
#define ENGINE_WINDOW_CURSOR_BODY_H
#include "common.h"
#include "engine/window/params.h"
#include "engine/object/runtime_linked_node.h"
struct ScriptController;

/* Head of the bodies in a script controller's window list: the window object, the attached message window and the
 * menu overlay it makes, and the cursors the overlay makes. A child has its own number in its parent: the parent
 * asks it to close through child_state, and the child sets its finished byte when it closes. */
typedef struct WindowNodeHead {
    DRAW_DESC draw; /* the window object and the cursors have a sprite and use only the first three words */
    struct WindowNodeHead *parent; /* the window that made this one; not set in the window object */
    u8 active; /* nonzero once the constructor has set the parent and the number */
    u8 pad_49;
    s16 index; /* number of this window in the two arrays of its parent */
    u8 child_state[2]; /* window object: attached message window, menu overlay; overlay: advance cursor, choice cursor */
    u8 pad_4E[2];
    u8 finished[2] __attribute__((aligned(2))); /* wait_both_window_flags tests both together */
    u8 pad_52[2];
    RuntimeLinkedNode owner_link; /* prepend_embedded_object_node links the window into its controller's list here */
} WindowNodeHead;

/* WindowNodeHead.finished */
enum WindowChildSignal {
    WINDOW_CHILD_PENDING = 0,
    WINDOW_CHILD_SIGNALED = 1,
    WINDOW_CHILD_REQUEST_CLOSE = 0xFF
};

/* child_state: what a window asks of a child */
enum WindowPartState {
    WINDOW_PART_CLOSE = 0xFE,  /* fade out or shrink, and end the cursors */
    WINDOW_PART_REMOVE = 0xFF  /* the child's node removes itself */
};

/* Body of the cursors (node + 0x20 of a window-list node); the cursor's sprite is the node's SpriteFrameState,
 * which the update callbacks receive as their third argument. unlink_window_part_when_asked tests the parent's
 * state byte only while head.active is set. */
typedef struct WindowCursorBody {
    WindowNodeHead head;
    u8 pad_60[4];
    u16 blink_frame;
    s16 variant_offset;
} WindowCursorBody;

/* The dispatcher passes the window body, position and sprite to handlers that use the body alone. The window
 * initializes, rotates in and creates the overlay, then waits for a reset or overlay signal and for both children
 * to finish before rotating out and cleaning up. The controller at +0x74 supplies the reset byte. */
typedef struct WindowObjectBody {
    WindowNodeHead head;
    u8 pad_60[8];
    void (*handler)();
    u8 pad_6C[8];
    struct ScriptController *controller;
} WindowObjectBody;
#endif
