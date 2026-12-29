#include "town/data.h"
#include "common.h"
#include "town/scene.h"
#include "engine/graphics/image_commands.h"
#include "sdk/libgpu.h"
#include "town/scene/script_hooks.h"

/* Upload both sb01_over_push images to VRAM, waiting for each transfer. */
s32 sb01_over_push(void) {
    LoadImage(&scene_image_rect_0, IMAGE_LOAD_WORDS);
    DrawSync(GPU_SYNC_WAIT);
    LoadImage(&scene_image_rect_1, SCENE_IMAGE_BUFFER_1);
    return DrawSync(GPU_SYNC_WAIT);
}
