#include "common.h"

#include "engine/window.h"

/* Invokes the window's handler. */
void invoke_window_object_callback(WindowObjectBody *window, ObjectPosition *position, SpriteFrameState *sprite) {
    window->handler(window, position, sprite);
}
