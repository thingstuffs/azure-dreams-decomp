#include "common.h"
#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/*
 * Clears the task state and registers task 6 and its follow-up callback.
 * transition_texture_resource is a global buffer of unknown size, registered as the task's entry. Its
 * declared size matters for matching.
 */
void begin_transition_texture_read(unsigned char *task_state)
{
    *task_state = 0;
    Control_CD(CdlReadN, &transition_texture_resource, 0);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, task_state);
}
