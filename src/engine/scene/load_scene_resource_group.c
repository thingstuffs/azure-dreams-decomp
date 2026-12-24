#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/resident_resources.h"
#include "engine/cd.h"
#include "engine/graphics/image_scratch.h"
#include "engine/scene.h"
#include "engine/scene/resource_group.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/node_update_data.h"
#include "engine/cd_commands.h"

/* The buffer of a packed read request. The disc stores the request as one word: the sector count above bit 22, the
 * destination address in the low 23 bits. So the address has to be made from an integer here. */
static __inline__ u8 *read_request_destination(s32 packed_target)
{
    return (u8 *)(packed_target & 0x7FFFFF);
}

/* Loads the entry's resource data and selects its working buffer. */
void load_scene_resource_group(s16 entry_index)
{
    s32 buffer_size;
    void *buffer_address;
    DispatchResourceRecord *entry;
    s32 resource_type;
    ResourceChunkRequest request_a;
    ResourceChunkRequest request_b;
    entry = &dispatch_resource_records[entry_index];
    resource_type = entry->mode;
    node_update_mode = 0;
    scene_geometry.cells = 0;
    if (resource_type != 0) {
        if (resource_type != 4) {
            if (runtime_dispatch_state.mode != resource_type) {
                u32 packed_info;
                s32 block_count;
                ResourceChunkRequest *resource_info;
                s32 block_offset;
                runtime_dispatch_state.mode = resource_type;
                block_count = scene_resource_group_counts[resource_type];
                resource_info = scene_resource_group_records[resource_type].read_descriptor;
                block_offset = 0;
                if ((block_count - 0x200) > 0) {
                    do {
                        pack_tagged_resource_descriptor(0x100,
                            read_request_destination(resource_info->words[CD_READ_PACKED_TARGET]) + (block_offset << 11),
                            request_a.words,
                            resource_info->words[CD_READ_START_SECTOR] + block_offset);
                        Control_CD(CdlReadN, request_a.words, 0);
                        block_offset += 0x100;
                        pack_tagged_resource_descriptor(0x100,
                            read_request_destination(resource_info->words[CD_READ_PACKED_TARGET]) + (block_offset << 11),
                            request_b.words,
                            resource_info->words[CD_READ_START_SECTOR] + block_offset);
                        Control_CD(CdlReadN, request_b.words, 0);
                        drain_cd_command_queue();
                        block_offset += 0x100;
                    }
                    while (block_offset < (block_count - 0x200));
                }
                packed_info = resource_info->words[CD_READ_PACKED_TARGET];
                block_count = packed_info >> 23;
                if (block_count != 0) {
                    pack_tagged_resource_descriptor(block_count, read_request_destination(packed_info) + (block_offset << 11),
                        request_a.words,
                        resource_info->words[CD_READ_START_SECTOR] + block_offset);
                    Control_CD(CdlReadN, request_a.words, 0);
                }
                drain_cd_command_queue();
            }
        }
        else {
            load_movie_overlay_once();
            movie_start_sector = *entry->movie->start_sector;
            movie_frame_control = entry->movie->frame_control;
        }
    }
    if (resource_type == 2) {
        buffer_size = 0x18800;
        buffer_address = &shared_decode_staging_buffer;
        gpu_scratch_buffer_base = buffer_address;
    }
    else {
        buffer_size = 0x38000;
        buffer_address = &gpu_scratch_ring_buffer;
        gpu_scratch_buffer_base = buffer_address;
    }
    gpu_scratch_ring_size = buffer_size;
    runtime_dispatch_state.update = scene_resource_group_records[resource_type].update;
}
