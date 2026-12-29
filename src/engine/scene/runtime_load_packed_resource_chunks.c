#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/cd.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/resource_type_list_layouts_data.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/data.h"

#include "slus/gpu_scratch_data.h"
#include "engine/cd_commands.h"


/* The scene category determines gpu_scratch_ring_size after the map has been unpacked. */
enum MapScratchRingSize {
    /* Limit the scratch ring to the smaller work area after loading a dungeon map */
    GPU_RING_AFTER_DUNGEON_MAP_BYTES = 0x4000,
    GPU_RING_AFTER_MAP_BYTES = 0x8000, /* Set the scratch capacity after loading a map outside the dungeon */
};

/* Packed map reads advance by the same sector count as the next request. */
enum MapChunkSize {
    MAP_CHUNK_SECTORS = 0x10, /* Read one compressed map chunk and advance to the next sector range */
};

/* Read the packed map file of an entry chunk by chunk, unpack the chunks one behind the other to `output`, and bind the
 * map's lists to the unpacked file. The chunks are read into the GPU scratch buffer, whose write pointer is set back
 * to its start at the end. */
void runtime_load_packed_resource_chunks(s16 entry_id, u8 *output)
{
    CdReadCommand request;
    u8 *map_base;
    u8 *buffer_start;
    s32 data_offset;
    s32 remaining;

    map_base = output;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    buffer_start = gpu_scratch_buffer_base;
    DrawSync(GPU_SYNC_WAIT);

    request = *(resource_type_list_layouts[entry_id]->read_command);
    remaining = resource_type_list_layouts[entry_id]->packed_chunk_count;
    data_offset = resource_type_list_layouts[entry_id]->read_command->location;

    if (remaining > 0) {
        do {
            Control_CD(CdlReadN, &request, 0);
            data_offset += MAP_CHUNK_SECTORS;
            drain_cd_command_queue();
            output = decompress_lz(gpu_scratch_write_pointer, output);
            remaining--;
            pack_tagged_resource_descriptor(MAP_CHUNK_SECTORS, 0, &request, data_offset);
        } while (remaining > 0);
    }

    relocate_resource_type_lists(map_base, entry_id);
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_DUNGEON) {
        gpu_scratch_ring_size = GPU_RING_AFTER_MAP_BYTES;
    } else {
        gpu_scratch_ring_size = GPU_RING_AFTER_DUNGEON_MAP_BYTES;
    }
    gpu_scratch_write_pointer = (void *)(((u32)buffer_start + 3) & ~3);
}
