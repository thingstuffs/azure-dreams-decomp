#ifndef ENGINE_SCENE_DISPATCH_IMAGE_H
#define ENGINE_SCENE_DISPATCH_IMAGE_H
#include "common.h"
#include "sdk/libgpu_types.h"

/* One image of a dispatch entry's images list (DispatchEntryHandlers.images; a null data pointer ends it):
 * compressed pixel data and the VRAM rectangle it is loaded into. */
typedef struct DispatchImage {
    u8 *data;
    RECT rect;
    s32 unk0C;
} DispatchImage;

void decode_and_upload_image_array(DispatchImage *images);

#endif
