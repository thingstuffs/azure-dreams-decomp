#ifndef ENGINE_GRAPHICS_TEXTURE_CLEAR_H
#define ENGINE_GRAPHICS_TEXTURE_CLEAR_H
#include "sdk/libgpu_types.h"

/* Only the RECT is used. Padding preserves high/low addressing for
 * these two independent imports and does not imply an array stride. */
typedef struct TextureClearRectStorage {
    RECT area;
    s32 pad_08;
} TextureClearRectStorage;

extern TextureClearRectStorage alternate_texture_clear_rect_0;
extern TextureClearRectStorage alternate_texture_clear_rect_1;
#endif
