#ifndef SHARED_SAVED_VIEW_VECTORS_H
#define SHARED_SAVED_VIEW_VECTORS_H

#include "sdk/libgte_matrix.h"

/* Saved copy of GameView's four short camera vectors: sync_saved_view_vectors compares the live view with it and
 * refreshes it on any change; the dungeon setup clears x and y together and z separately, leaving each pad. */
typedef struct SavedViewVectors {
    SVECTOR view_offset, view_rotation_offset, camera_position, camera_rotation;
} SavedViewVectors;

extern SavedViewVectors saved_view_vectors;

#endif
