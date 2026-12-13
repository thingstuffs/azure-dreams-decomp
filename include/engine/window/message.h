#ifndef ENGINE_WINDOW_MESSAGE_H
#define ENGINE_WINDOW_MESSAGE_H
/* Prototypes of the functions defined in src/engine/window/message/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct ObjectPosition;
struct AttachedMessageWindowBody;
struct WindowTextureRect;
struct MessageWindow;

/* copy_window_offset_rectangle.c */
void copy_window_offset_rectangle(struct WindowTextureRect *destination, struct MessageWindow *source);

/* grow_window_extent_to_limit.c */
void grow_window_extent_to_limit(struct AttachedMessageWindowBody *window, struct ObjectPosition *position);

/* queue_window_texture_draw_mode.c */
void queue_window_texture_draw_mode(s32 ot_index);

/* shrink_window_extent_to_minimum.c */
void shrink_window_extent_to_minimum(struct AttachedMessageWindowBody *window, struct ObjectPosition *position);

#endif
