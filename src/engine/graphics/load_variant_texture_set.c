#include "common.h"
#include "shared/game_state.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "slus.h"
#include "slus/gp_af3_pair.h"
#include "town/map/variant_data.h"

/* Loads shared and variant-specific resources, then processes the selected table entry. */
void load_variant_texture_set(void)
{
    u8 load_status;
    u8 *resource;
    s32 command;

    load_status = 0;
    Control_CD(6, scene_common_texture_resource_0, 0);
    Control_CD(0xFF, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands((void *)0x80020000, gpu_scratch_write_pointer);
    DrawSync(0);
    load_status = 0;
    Control_CD(6, scene_common_texture_resource_1, 0);
    Control_CD(0xFF, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands((void *)0x80020000, gpu_scratch_write_pointer);
    DrawSync(0);
    load_status = 0;
    Control_CD(6, scene_common_texture_resource_2, 0);
    Control_CD(0xFF, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands((void *)0x80020000, gpu_scratch_write_pointer);
    DrawSync(0);
    load_status = 0;
    Control_CD(6, scene_common_texture_resource_3, 0);
    Control_CD(0xFF, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands((void *)0x80020000, gpu_scratch_write_pointer);
    DrawSync(0);
    load_status = 0;

    switch (town_map_variant) {
    case 0:
    case 1:
    default:
        switch (GAME_STATE->map_variant) {
        default:
            command = 6;
            resource = scene_variant_texture_resource_0;
            break;
        case 11:
            command = 6;
            resource = scene_variant_texture_resource_1;
            break;
        case 12:
            command = 6;
            resource = scene_variant_texture_resource_2;
            break;
        case 13:
            command = 6;
            resource = scene_variant_texture_resource_3;
            break;
        }
        break;
    case 2:
        command = 6;
        resource = scene_variant_texture_resource_4;
        break;
    case 3:
        switch (GAME_STATE->map_variant) {
        default:
            command = 6;
            resource = scene_variant_texture_resource_5;
            break;
        case 11:
            command = 6;
            resource = scene_variant_texture_resource_6;
            break;
        case 12:
            command = 6;
            resource = scene_variant_texture_resource_7;
            break;
        case 13:
            command = 6;
            resource = scene_variant_texture_resource_8;
            break;
        }
        break;
    }

    Control_CD(command, resource, 0);
    Control_CD(0xFF, set_byte_one, &load_status);
    drain_cd_command_queue();
    run_image_load_commands((void *)0x80020000, gpu_scratch_write_pointer);
    DrawSync(0);
    runtime_load_packed_resource_chunks(town_map_variants[town_map_variant].entry_kind, town_map_resource_stream);
}
