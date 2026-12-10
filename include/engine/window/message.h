#ifndef ENGINE_WINDOW_MESSAGE_H
#define ENGINE_WINDOW_MESSAGE_H
/* Prototypes of the functions defined in src/engine/window/message/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct S_80035ABC_0;
typedef struct S_80035ABC_0 WindowExtentEntry;
struct S_80035C44_0;
struct AttachedMessageWindowBody;
struct S_80036988_0;
struct MessageWindow;

/* copy_window_offset_rectangle.c */
void copy_window_offset_rectangle(struct S_80036988_0 *destination, struct MessageWindow *source);

/* grow_window_extent_to_limit.c */
void grow_window_extent_to_limit(struct AttachedMessageWindowBody *window, struct S_80035C44_0 *progress);

/* queue_window_texture_draw_mode.c */
void queue_window_texture_draw_mode(s32 ot_index);

/* shrink_window_extent_to_minimum.c */
void shrink_window_extent_to_minimum(struct AttachedMessageWindowBody *window, struct S_80035ABC_0 *entry);

#endif
