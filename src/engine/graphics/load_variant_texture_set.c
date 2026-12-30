#include "common.h"
#include "shared/game_state.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"
#include "town/map/variant_data.h"
#include "engine/cd_commands.h"

/* Load four shared image sets and one for the town map variant, using goods history except for variant 2. Unpack
 * the variant's map data. */
void load_variant_texture_set(void) {
    u8 load_status;
    u8 *resource;
    s32 command;

    load_status = 0;
    Control_CD(CdlReadN, scene_common_texture_resource_0, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    load_status = 0;
    Control_CD(CdlReadN, scene_common_texture_resource_1, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    load_status = 0;
    Control_CD(CdlReadN, scene_common_texture_resource_2, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    load_status = 0;
    Control_CD(CdlReadN, scene_common_texture_resource_3, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    load_status = 0;

    switch (town_map_variant) {
    case 0:
    case 1:
    default:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default:
            command = CdlReadN;
            resource = scene_variant_texture_resource_0;
            break;
        case 11:
            command = CdlReadN;
            resource = scene_variant_texture_resource_1;
            break;
        case 12:
            command = CdlReadN;
            resource = scene_variant_texture_resource_2;
            break;
        case 13:
            command = CdlReadN;
            resource = scene_variant_texture_resource_3;
            break;
        }
        break;
    case 2:
        command = CdlReadN;
        resource = scene_variant_texture_resource_4;
        break;
    case 3:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default:
            command = CdlReadN;
            resource = scene_variant_texture_resource_5;
            break;
        case 11:
            command = CdlReadN;
            resource = scene_variant_texture_resource_6;
            break;
        case 12:
            command = CdlReadN;
            resource = scene_variant_texture_resource_7;
            break;
        case 13:
            command = CdlReadN;
            resource = scene_variant_texture_resource_8;
            break;
        }
        break;
    }

    Control_CD(command, resource, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    runtime_load_packed_resource_chunks(town_map_variants[town_map_variant].tile_entry, town_map_resource_buffer);
}

/* Calls file_load_com with & direct_load_resource_descriptor. */
void load_direct_resource_descriptor(void) {
    file_load_com(&direct_load_resource_descriptor);
}
