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


/* Processes the selected entry stream and updates the drawing buffer and mode mask. */
void runtime_load_packed_resource_chunks(s16 entry_id, u8 *stream)
{
    ResourceChunkRequest request;
    u8 *stream_start;
    u8 *buffer_start;
    s32 data_offset;
    s32 remaining;

    stream_start = stream;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    buffer_start = gpu_scratch_buffer_base;
    DrawSync(0);

    request = *(resource_type_list_layouts[entry_id]->data);
    remaining = resource_type_list_layouts[entry_id]->packed_chunk_count;
    data_offset = resource_type_list_layouts[entry_id]->data->words[CD_READ_START_SECTOR];

    if (remaining > 0) {
        do {
            Control_CD(CdlReadN, request.words, 0);
            data_offset += 0x10;
            drain_cd_command_queue();
            stream = decompress_lz(gpu_scratch_write_pointer, stream);
            remaining--;
            pack_tagged_resource_descriptor(0x10, 0, request.words, data_offset);
        } while (remaining > 0);
    }

    relocate_resource_type_lists(stream_start, entry_id);
    if (runtime_dispatch_state.mode != 2) {
        gpu_scratch_ring_size = 0x8000;
    } else {
        gpu_scratch_ring_size = 0x4000;
    }
    gpu_scratch_write_pointer = (void *)(((u32)buffer_start + 3) & ~3);
}
