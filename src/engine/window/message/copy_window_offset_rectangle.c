#include "common.h"
#include "m2c_compat.h"

#include "engine/message.h"
#include "engine/window/message.h"

typedef struct S_80036988_0 {
    u8 pad_00[0x8];
    s16 unk_08;
    s16 unk_0A;
    u16 unk_0C;
    u16 unk_0E;
} S_80036988_0;   /* arg0 in copy_window_offset_rectangle */


/* Copy four fields, adding the source offsets to the first two. */
void copy_window_offset_rectangle(S_80036988_0 *destination, MessageWindow *source) {
    destination->unk_08 = (s16) (source->texture_rect.x + source->x_offset);
    destination->unk_0A = (s16) (source->texture_rect.y + source->scroll_offset);
    destination->unk_0C = (u16) source->width;
    destination->unk_0E = (u16) source->height;
}
