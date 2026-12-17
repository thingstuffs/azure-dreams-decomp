#include "town/scene/flags/indexed_flag_data.h"

/* Copies the complete State value into D_80701964. */
void copy_indexed_flag_words(IndexedFlagWords *state) { scene_indexed_flag_words = *state; }
