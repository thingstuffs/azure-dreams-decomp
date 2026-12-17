#ifndef TOWN_MINIGAME_IMAGE_LABELS_H
#define TOWN_MINIGAME_IMAGE_LABELS_H

#include "common.h"

typedef struct {
    s32 v[4];
} Word4;

struct SpriteSourceEntry;
typedef struct RaceTrackSpriteSources {
    struct SpriteSourceEntry *entries[4];
} RaceTrackSpriteSources;

extern RaceTrackSpriteSources race_track_projected_sprite_source_pointers[];
extern Word4 tako_score_label[];

#endif
