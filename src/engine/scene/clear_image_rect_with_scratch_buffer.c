#include "common.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "slus.h"

/* Allocates and zeroes an image buffer, then loads it into the destination rectangle. */
void clear_image_rect_with_scratch_buffer(RECT *rect) {
    s32 *image_buffer;

    image_buffer = alloc_gpu_scratch_ring((rect->w >> 1) * rect->h);
    zero_words(image_buffer, (rect->w >> 1) * rect->h);
    LoadImage(rect, image_buffer);
}
