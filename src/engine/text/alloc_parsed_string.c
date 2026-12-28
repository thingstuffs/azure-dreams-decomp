#include "common.h"
#include "engine/text.h"
#include "engine/resource.h"

/* Returns 1 if the NUL-terminated string contains a byte other than
 * space (0x20) or newline (0x0A) before its terminator, else 0. */

/* Only the size 0x100 is passed to allocate_node_body, and the pointer it passes on from
 * create_node_with_optional_removal_counter is used. */

/* Builds the glyphs of a text in a new buffer. Returns NULL if the text is blank or allocation fails. */
void *alloc_parsed_string(char *text, int parse_arg)
{
    void *buffer = 0;

    if (has_byte_other_than_space_or_newline(text) != 0) {
        buffer = allocate_node_body(0x100);
        if (buffer != 0)
            build_positioned_text_glyphs(buffer, text, parse_arg);
    }

    return buffer;
}
