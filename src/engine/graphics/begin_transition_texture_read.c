#include "common.h"
#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Clears the ready byte, queues the CD read of the transition texture, then queues a callback that sets the byte.
 */
void begin_transition_texture_read(unsigned char *image_ready) {
    *image_ready = 0;
    Control_CD(CdlReadN, &transition_texture_resource, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, image_ready);
}
