#include "common.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "engine/scene/palette_resource.h"

/* The trailing words preserve high/low addressing of this single pointer. */
typedef struct {
    LoadedPaletteHeader *data;
    s32 pad4;
    s32 pad8;
} S_80081480;

extern S_80081480 gpu_scratch_write_pointer;


/* Processes the selected element, waits for drawing, and redraws the target VRAM tile. */
s32 load_resource_and_mirror_palette(s32 elem_index, s32 array_index)
{
    s32 tile_index;

    file_load_com(&palette_resource_descriptors[array_index][elem_index]);
    drain_cd_command_queue();
    tile_index = gpu_scratch_write_pointer.data->tile_index;
    DrawSync(0);
    return copy_processed_vram_tile_backward(tile_index);
}
