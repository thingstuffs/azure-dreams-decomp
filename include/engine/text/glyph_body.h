#ifndef ENGINE_TEXT_GLYPH_BODY_H
#define ENGINE_TEXT_GLYPH_BODY_H

#include "common.h"

/* Node body of one line of text. build_text_glyph_sprites draws the text at the place given; what stands before the
 * colour belongs to the routine that updates the node. */
typedef struct TextGlyphBody {
    s16 state;
    s16 timer;      /* ticks until the text shows, or until its node goes */
    u8 *text;
    s16 *value;     /* the number the update routine writes into the text */
    void *owner;    /* body of the game or scene the text belongs to; it tells when the text goes */
    s32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    u16 flags;      /* bit 0: draw half transparent; bit 1: do not draw */
    u8 pad_1E[0x12]; /* the copied start values are 0x30 bytes long */
} TextGlyphBody;

#endif
