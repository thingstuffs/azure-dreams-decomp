#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Clears the ready byte, queues the CD read of the transition data, then queues a callback that sets the byte. */
void scene_begin_transition_data_read(u8 *data_ready) {
    *data_ready = 0;
    Control_CD(CdlReadN, &transition_data_resource, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, data_ready);
}
