#include "common.h"

typedef struct { s32 words[15]; } State;
extern State scene_indexed_flag_words;
/* Copies the complete State value into D_80701964. */
void copy_indexed_flag_words(State *state) { scene_indexed_flag_words = *state; }
