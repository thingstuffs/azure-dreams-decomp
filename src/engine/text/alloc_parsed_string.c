#include "common.h"
#include "engine/text.h"
#include "engine/resource.h"

/* Builds the glyphs of a text in a new buffer. Returns NULL if the text is blank or allocation fails. */
void *alloc_parsed_string(char *text, int style)
{
    void *buffer = 0;

    if (has_byte_other_than_space_or_newline(text) != 0) {
        buffer = allocate_node_body(0x100);
        if (buffer != 0)
            build_positioned_text_glyphs(buffer, text, style);
    }

    return buffer;
}
