#include "common.h"
#include "engine/scene/palette_resource.h"

#include "engine/cd.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"
#include "engine/cd_commands.h"



/* Reads a texture and uploads it to VRAM, then reads the town menu code module; the status byte is cleared before each read. */
void load_scene_texture_and_data(s8 *status) {
    *status = 0;
    Control_CD(CdlReadN, &scene_paired_texture_resource, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, status);
    drain_cd_command_queue();
    run_image_load_commands(IMAGE_LOAD_BUFFER, gpu_scratch_write_pointer);
    DrawSync(GPU_SYNC_WAIT);
    *status = 0;
    Control_CD(CdlReadN, &scene_texture_data_resource, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, status);
    drain_cd_command_queue();
}
