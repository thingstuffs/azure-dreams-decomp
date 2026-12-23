#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/*
 * Clears the state byte and registers two callbacks, binding the default handler to it.
 *
 * Control_CD(kind, callback, arg) - registers a callback in some table
 */
void scene_begin_transition_data_read(u8 *state)
{
    *state = 0;
    Control_CD(CdlReadN, &transition_data_resource, 0);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, state);
}
