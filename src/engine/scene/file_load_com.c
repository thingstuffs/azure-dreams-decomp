#include "common.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/scene/command_words.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/gp_af3_pair.h"
#include "engine/cd_commands.h"


/* Reads a file from disc to its destination, or to the GPU scratch buffer if it names none, and runs its image load
 * commands. */
void file_load_com(CdReadCommand *descriptor)
{
    s32 id_or_base;
    void *scratch;
    void *offset_base;
    void *id_base;

    DrawSync(0);
    id_or_base = descriptor->sectors_and_destination & 0x7FFFFF;
    if (id_or_base == 0) {
        offset_base = gpu_scratch_buffer_base;
        gpu_scratch_write_pointer = offset_base;
        id_or_base = (s32)offset_base;
        scratch = offset_base + ((descriptor->sectors_and_destination & 0xFF800000) >> 12);
    } else {
        id_base = gpu_scratch_buffer_base;
        id_or_base |= 0x80000000;
        gpu_scratch_write_pointer = id_base;
        scratch = id_base;
    }
    Control_CD(CdlReadN, descriptor, 0);
    drain_cd_command_queue();
    run_image_load_commands((u8 *)id_or_base, scratch);
}
