#include "common.h"
#include "town/devkit/scene_copy.h"
#include "town/devkit.h"

extern CopyBlock devkit_scene_copy_buffer[];

/* Copy 52 bytes from the source to the scene copy buffer. */
void copy_scene_buffer_data(CopyBlock *source) {
    CopyBlock *dst = devkit_scene_copy_buffer;
    CopyBlock *src = source;
    CopyBlock *end = src + 3;

    do {
        *dst = *src;
        src++;
        dst++;
    } while (src != end);
    dst->words[0] = src->words[0];
}
