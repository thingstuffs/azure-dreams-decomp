#include "common.h"
#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Clears the ready byte, queues the CD read of the transition texture, then queues a callback that sets the byte.
 */
void begin_transition_texture_read(unsigned char *task_state)
{
    *task_state = 0;
    Control_CD(CdlReadN, &transition_texture_resource, 0);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, task_state);
}
