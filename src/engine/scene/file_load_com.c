#include "common.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/scene/command_words.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/audio/sound_set_resources.h"
#include "engine/cd_commands.h"

/* Reads a file from disc to its destination, or to the GPU scratch buffer if it names none, and runs its image load
 * commands. */
void file_load_com(CdReadCommand *descriptor) {
    s32 destination;
    u32 *scratch;
    void *offset_base;
    void *scratch_base;

    DrawSync(GPU_SYNC_WAIT);
    destination = descriptor->sectors_and_destination & CD_READ_ADDRESS_MASK;
    if (destination == 0) {
        offset_base = gpu_scratch_buffer_base;
        gpu_scratch_write_pointer = offset_base;
        destination = (s32)offset_base;
        scratch = offset_base + ((descriptor->sectors_and_destination & CD_READ_SECTOR_MASK) >> 12);
    } else {
        scratch_base = gpu_scratch_buffer_base;
        destination |= PSX_KSEG0_BASE;
        gpu_scratch_write_pointer = scratch_base;
        scratch = scratch_base;
    }
    Control_CD(CdlReadN, descriptor, NULL);
    drain_cd_command_queue();
    run_image_load_commands((CdImageStreamCommand *)destination, scratch);
}
