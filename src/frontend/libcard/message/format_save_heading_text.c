#include "common.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/save_heading.h"
#include "main/data.h"
#include "engine/text.h"

/* Writes the save heading text, card_boot_save_heading_message, into the heading's text buffer. */
void format_save_heading_text(CardHeadingDrawState *heading) {
    decode_fullwidth_text(heading->heading_glyphs, &card_boot_save_heading_message[0], GLYPH_LABEL_STYLE);
}
