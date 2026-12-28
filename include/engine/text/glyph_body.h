#ifndef ENGINE_TEXT_GLYPH_BODY_H
#define ENGINE_TEXT_GLYPH_BODY_H

#include "common.h"

/* TextGlyphBody.flags. */
#define TEXT_SEMI_TRANS 0x1 /* drawn semi-transparent, mixed by blend_mode */
#define TEXT_HIDDEN 0x2     /* not drawn */

/* Node body of one line of text. build_text_glyph_sprites draws the text at the place given; what stands before the
 * colour belongs to the routine that updates the node. */
typedef struct TextGlyphBody {
    s16 state;
    s16 timer;      /* ticks until the text shows, or until its node goes */
    u8 *text;
    s16 *number;     /* the number the update routine writes into the text */
    void *owner;    /* body of the game or scene that made the text. The maker stores it and installs an update routine
                     * that knows its type; only that routine reads it, for the number to show and for when the text goes.
                     * TownCollectionSequence, MoleGameController, GymState, TakoMinigameState, KeimaSelectionMenu,
                     * FallingSceneController, TownScoreCounterBody */
    s32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    u16 flags;      /* TEXT_SEMI_TRANS, TEXT_HIDDEN */
    u8 pad_1E[0x12]; /* the copied start values are 0x30 bytes long */
} TextGlyphBody;

#endif
