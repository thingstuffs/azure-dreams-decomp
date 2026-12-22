#include "common.h"
#include "engine/text.h"
#include "engine/resource.h"

/* Returns 1 if the NUL-terminated string contains a byte other than
 * space (0x20) or newline (0x0A) before its terminator, else 0. */

/* Only the size 0x100 is passed to allocate_node_body, and the pointer it passes on from
 * create_node_with_record_pair is used. */

/*
 * Parses nonblank text into a new 0x100-byte buffer, returning NULL if blank or allocation fails.
 *
 * Parses/tokenizes string a1 into buffer a0, using a2 as an auxiliary argument (still unmatched,
 * INCLUDE_ASM'd in code.c).
 */
void *alloc_parsed_string(char *text, int parse_arg)
{
    void *buffer = 0;

    if (string_has_non_whitespace(text) != 0) {
        buffer = allocate_node_body(0x100);
        if (buffer != 0)
            build_positioned_text_glyphs(buffer, text, parse_arg);
    }

    return buffer;
}
