/* The same code as func_808834DC, linked at another address. */
#include "town/scene/event_buffer_data.h"
#include "town/devkit/scene_copy.h"
#include "common.h"
#include "town/scene.h"


/* Copy 52 bytes from the source to the global buffer at offset 0xE34. */
void copy_block_to_global_buffer(CopyBlock *source) {
    CopyBlock *dst = (CopyBlock *)(D_0000001C + 0xE34);
    CopyBlock *src = source;
    CopyBlock *end = src + 3;

    do {
        *dst = *src;
        src++;
        dst++;
    } while (src != end);
    dst->words[0] = src->words[0];
}
