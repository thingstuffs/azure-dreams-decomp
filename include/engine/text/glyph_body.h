#ifndef ENGINE_TEXT_GLYPH_BODY_H
#define ENGINE_TEXT_GLYPH_BODY_H

#include "common.h"

/* TextGlyphBody.flags. */
enum TextGlyphFlags {
    TEXT_SEMI_TRANS = 0x1, /* Blend glyphs using blend_mode. */
    TEXT_HIDDEN = 0x2      /* Leave glyphs out of the ordering table. */
};

/* Node body of one line of text. build_text_glyph_sprites draws the text at the place given; state, timer and value
 * belong to the routine that updates the node. */
typedef struct TextGlyphBody {
    s16 state;
    s16 timer;      /* ticks until the text shows, or until its node goes */
    u8 *text;
    s16 *number;     /* the number the update routine writes into the text */
    /* The maker stores a game or scene body. Only its installed update routine reads it and knows its type. Owner
     * state controls removal. Scores use *number or a separate array. Owners include TownCollectionSequence,
     * MoleGameController, GymState, TakoMinigameState and KeimaSelectionMenu. */
    void *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    u16 flags;      /* TEXT_SEMI_TRANS, TEXT_HIDDEN */
    u8 pad_1E[0x12]; /* the copied start values are 0x30 bytes long */
} TextGlyphBody;

#endif
