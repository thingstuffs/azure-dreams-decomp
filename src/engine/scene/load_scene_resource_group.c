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

extern ResourceReadState scene_geometry[];

/* Loads the entry's resource data and selects its working buffer. */
void load_scene_resource_group(s16 entry_index)
{
    DispatchResourceRecord *entry;
    s32 resource_type;
    ResourceChunkRequest request_a;
    ResourceChunkRequest request_b;
    entry = &dispatch_resource_records[entry_index];
    resource_type = entry->mode;
    node_update_mode = 0;
    scene_geometry[0].map_base = 0;
    if (resource_type != 0) {
        if (resource_type != 4) {
            if (runtime_dispatch_state.mode != resource_type) {
                s32 block_count;
                ResourceChunkRequest *resource_info;
                s32 block_offset;
                runtime_dispatch_state.mode = resource_type;
                block_count = scene_resource_group_counts[resource_type];
                resource_info = scene_resource_group_records[resource_type].read_descriptor;
                block_offset = 0;
                if ((block_count - 0x200) > 0) {
                    u32 offset_mask;
                    ResourceChunkRequest *next_request;
                    offset_mask = 0x7FFFFF;
                    next_request = &request_b;
                    do {
                        pack_tagged_resource_descriptor(0x100,
                            (resource_info->words[CD_READ_PACKED_TARGET] & offset_mask) + (block_offset << 11),
                            request_a.words,
                            resource_info->words[CD_READ_START_SECTOR] + block_offset);
                        Control_CD(6, request_a.words, 0);
                        block_offset += 0x100;
                        pack_tagged_resource_descriptor(0x100,
                            (resource_info->words[CD_READ_PACKED_TARGET] & offset_mask) + (block_offset << 11),
                            next_request->words,
                            resource_info->words[CD_READ_START_SECTOR] + block_offset);
                        Control_CD(6, next_request->words, 0);
                        drain_cd_command_queue();
                        block_offset += 0x100;
                    }
                    while (block_offset < (block_count - 0x200));
                }
                {
                    u32 packed_info = resource_info->words[CD_READ_PACKED_TARGET];
                    block_count = packed_info >> 23;
                    if (block_count != 0) {
                        pack_tagged_resource_descriptor(block_count, (packed_info & 0x7FFFFF) + (block_offset << 11),
                            request_a.words,
                            resource_info->words[CD_READ_START_SECTOR] + block_offset);
                        Control_CD(6, request_a.words, 0);
                    }
                    drain_cd_command_queue();
                }
            }
        }
        else {
            load_movie_overlay_once();
            movie_start_sector = *entry->movie->start_sector;
            movie_frame_control = entry->movie->frame_control;
        }
    }
    {
        s32 buffer_size;
        void *buffer_address;
        if (resource_type == 2) {
            buffer_size = 0x18800;
            buffer_address = (&shared_decode_staging_buffer);
            gpu_scratch_buffer_base = buffer_address;
        }
        else {
            buffer_size = 0x38000;
            buffer_address = (&gpu_scratch_ring_buffer);
            gpu_scratch_buffer_base = buffer_address;
        }
        gpu_scratch_ring_size = buffer_size;
    }
    runtime_dispatch_state.update = scene_resource_group_records[resource_type].update;
}
