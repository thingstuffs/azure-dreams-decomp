#include "common.h"
#include "town/scene/dialogue.h"
#include "town/data.h"

/* Prepare and return the shared text buffer using the source and shared_text_buffer_suffix_text. */
void *prepare_shared_text_buffer(const char *source)
{
    copy_string(scene_shared_text_buffer, source);
    append_string(scene_shared_text_buffer, shared_text_buffer_suffix_text);
    return scene_shared_text_buffer;
}
