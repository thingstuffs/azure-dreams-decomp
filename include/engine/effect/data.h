#ifndef ENGINE_EFFECT_DATA_H
#define ENGINE_EFFECT_DATA_H

#include "engine/effect/cd_sequence.h"

/* The ticks at which the fades of the CD cue start, in the records of the text cues with nothing but the tick filled. A
 * matching tick starts the next fade. A zero tick ends the list. */
extern const CdCueSequenceFrame cd_cue_effect_visual_data[8]; /* seven steps and the end */

#endif
