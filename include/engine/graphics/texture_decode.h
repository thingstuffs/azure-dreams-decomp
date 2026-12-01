#ifndef ENGINE_GRAPHICS_TEXTURE_DECODE_H
#define ENGINE_GRAPHICS_TEXTURE_DECODE_H

#include "common.h"
#include "sdk/libgpu_types.h"

void decode_compressed_image_to_vram(void *src, RECT *rect);
void decode_upload_image_from_wrapping_buffer(void *encoded_data, RECT *image_rect);

#endif
