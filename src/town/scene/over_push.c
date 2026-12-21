#include "common.h"
#include "town/scene.h"
#include "sdk/libgpu.h"
#include "town/scene/script_hooks.h"

/* Upload both sb01_over_push images to VRAM, waiting for each transfer. */
s32 sb01_over_push(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    LoadImage(&D_800D43B0, SCENE_IMAGE_BUFFER_0);
    DrawSync(0);
    LoadImage(&D_800D43B8, SCENE_IMAGE_BUFFER_1);
    return DrawSync(0);
}
