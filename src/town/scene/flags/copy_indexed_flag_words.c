#include "common.h"

typedef struct { s32 words[15]; } IndexedFlagWords;
extern IndexedFlagWords scene_indexed_flag_words;
/* Copies the complete State value into D_80701964. */
void copy_indexed_flag_words(IndexedFlagWords *state) { scene_indexed_flag_words = *state; }
