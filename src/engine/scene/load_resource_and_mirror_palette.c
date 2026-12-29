#include "common.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "engine/scene/palette_resource.h"
#include "engine/graphics/image_commands.h"

#include "slus/gpu_scratch_data.h"
#include "slus.h"

/* Loads an element's resource and, after drawing ends, writes a copy of its 16-color palette, with bit 15 set on
 * colors 1 to 15, two rows above it. */
s32 load_resource_and_mirror_palette(s32 elem_index, s32 array_index)
{
    CdImageStreamCommand *commands;
    s32 tile_index;

    file_load_com(&palette_resource_descriptors[array_index][elem_index]);
    drain_cd_command_queue();
    commands = gpu_scratch_write_pointer;
    tile_index = (s16)commands[1].args.upload.clut_id; /* the picture comes first, then its palette row */
    DrawSync(GPU_SYNC_WAIT);
    return copy_processed_vram_tile_backward(tile_index);
}

/* Load the indexed entry from table zero. */
void load_default_object_palette(short index)
{
    load_resource_and_mirror_palette(index, 0);
}

/* Load the indexed entry from table one and return the result. */
int load_wand_palette(short index)
{
    return load_resource_and_mirror_palette(index, 1);
}

/* Load the indexed entry from table two. */
void load_equipment_change_palette(short index)
{
    load_resource_and_mirror_palette(index, 2);
}
