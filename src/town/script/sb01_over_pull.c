#include "town/data.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "town/scene.h"
#include "engine/graphics/image_commands.h"


/* Save both scene image rectangles, waiting for each VRAM transfer. */
void sb01_over_pull(void) {
    StoreImage(&scene_image_rect_0, IMAGE_LOAD_WORDS);
    DrawSync(GPU_SYNC_WAIT);
    StoreImage(&scene_image_rect_1, SCENE_IMAGE_BUFFER_1);
    DrawSync(GPU_SYNC_WAIT);
}
