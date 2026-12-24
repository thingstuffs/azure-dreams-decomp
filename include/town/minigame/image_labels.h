#ifndef TOWN_MINIGAME_IMAGE_LABELS_H
#define TOWN_MINIGAME_IMAGE_LABELS_H

#include "common.h"
#include "sdk/libgpu.h"
#include "shared/word_blocks.h"

struct SpriteSourceEntry;
typedef struct RaceTrackSpriteSources {
    struct SpriteSourceEntry *entries[4];
} RaceTrackSpriteSources;

extern RaceTrackSpriteSources race_track_projected_sprite_source_pointers[];
extern WordBlock16 tako_score_label[];

/* The cursor update selects the normal or available image for MoveImage. */
typedef struct InteractionCursorRects {
    RECT entries[2];
} InteractionCursorRects;

extern InteractionCursorRects interaction_cursor_vram_rects;

#endif
