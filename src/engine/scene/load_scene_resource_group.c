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

/* Destination of a packed read request: one word holds the sector count above bit 22 and the address in the low 23
 * bits, so the address is made from an integer. */
static __inline__ u8 *read_request_destination(s32 packed_target) {
    return (u8 *)(packed_target & CD_READ_ADDRESS_MASK);
}

/* The scene loader issues two full reads per batch before the final descriptor. */
enum SceneReadSize {
    SCENE_READ_SECTORS = 0x100, /* Advance the source and destination by the number of sectors in one full read */
    SCENE_READ_PAIR_SECTORS = 0x200, /* Issue another pair of full reads only while more than a pair remains */
};

/* Loads the entry's resource data and selects its working buffer. */
void load_scene_resource_group(s16 entry_index) {
    s32 buffer_size;
    void *buffer_address;
    DispatchResourceRecord *entry;
    s32 scene_category;
    CdReadCommand request_a;
    CdReadCommand request_b;
    entry = &dispatch_resource_records[entry_index];
    scene_category = entry->mode;
    node_update_mode = NODE_UPDATE_NORMAL;
    scene_geometry.cells = NULL;
    if (scene_category != 0) {
        if (scene_category != SCENE_CATEGORY_MOVIE) {
            if (runtime_dispatch_state.mode != scene_category) {
                u32 packed_info;
                s32 block_count;
                CdReadCommand *resource_info;
                s32 block_offset;
                runtime_dispatch_state.mode = scene_category;
                block_count = scene_resource_group_counts[scene_category];
                resource_info = scene_resource_group_records[scene_category].read_descriptor;
                block_offset = 0;
                if ((block_count - SCENE_READ_PAIR_SECTORS) > 0) {
                    do {
                        pack_tagged_resource_descriptor(
                            SCENE_READ_SECTORS,
                            read_request_destination(resource_info->sectors_and_destination) + (block_offset << 11),
                            &request_a, resource_info->location + block_offset);
                        Control_CD(CdlReadN, &request_a, NULL);
                        block_offset += SCENE_READ_SECTORS;
                        pack_tagged_resource_descriptor(
                            SCENE_READ_SECTORS,
                            read_request_destination(resource_info->sectors_and_destination) + (block_offset << 11),
                            &request_b, resource_info->location + block_offset);
                        Control_CD(CdlReadN, &request_b, NULL);
                        drain_cd_command_queue();
                        block_offset += SCENE_READ_SECTORS;
                    } while (block_offset < (block_count - SCENE_READ_PAIR_SECTORS));
                }
                packed_info = resource_info->sectors_and_destination;
                block_count = packed_info >> CD_READ_SECTOR_SHIFT;
                if (block_count != 0) {
                    pack_tagged_resource_descriptor(block_count,
                                                    read_request_destination(packed_info) + (block_offset << 11),
                                                    &request_a, resource_info->location + block_offset);
                    Control_CD(CdlReadN, &request_a, NULL);
                }
                drain_cd_command_queue();
            }
        } else {
            load_movie_overlay_once();
            movie_start_sector = *entry->movie->start_sector;
            movie_frame_control = entry->movie->frame_control;
        }
    }
    if (scene_category == SCENE_CATEGORY_DUNGEON) {
        buffer_size = 0x18800;
        buffer_address = &dungeon_scratch_ring_buffer;
        gpu_scratch_buffer_base = buffer_address;
    } else {
        buffer_size = 0x38000;
        buffer_address = &gpu_scratch_ring_buffer;
        gpu_scratch_buffer_base = buffer_address;
    }
    gpu_scratch_ring_size = buffer_size;
    runtime_dispatch_state.update = scene_resource_group_records[scene_category].update;
}
