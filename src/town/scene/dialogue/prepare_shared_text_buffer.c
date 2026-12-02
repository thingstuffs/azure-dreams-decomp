#include "common.h"
#include "town/scene/dialogue.h"
#include "town/data.h"


/* Prepare and return the shared text buffer using the source and shared_text_buffer_suffix_text. */
void *prepare_shared_text_buffer(s32 source)
{
    u32 call_arg;

    call_arg = source;
    copy_string(scene_shared_text_buffer, call_arg);
    append_string(scene_shared_text_buffer, shared_text_buffer_suffix_text);
    return scene_shared_text_buffer;
}
