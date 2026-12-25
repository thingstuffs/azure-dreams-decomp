#include "common.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "engine/scene/palette_resource.h"
#include "engine/graphics/image_commands.h"

#include "slus/gpu_scratch_data.h"


/* Processes the selected element, waits for drawing, and redraws the target VRAM tile. */
s32 load_resource_and_mirror_palette(s32 elem_index, s32 array_index)
{
    CdImageStreamCommand *commands;
    s32 tile_index;

    file_load_com(&palette_resource_descriptors[array_index][elem_index]);
    drain_cd_command_queue();
    commands = gpu_scratch_write_pointer;
    tile_index = (s16)commands[1].args.upload.x; /* the picture comes first, then its palette row */
    DrawSync(0);
    return copy_processed_vram_tile_backward(tile_index);
}
