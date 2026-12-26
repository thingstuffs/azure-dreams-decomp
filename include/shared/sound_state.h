#ifndef SHARED_SOUND_STATE_H
#define SHARED_SOUND_STATE_H
#include "shared/sound_volume.h"
/* Older declarations of the same data can exist beside these. The names D_80084864 and D_80084904 point
 * inside these objects and do not show separate data. */
extern SoundPlaybackState sound_playback_state;
extern SoundTask sound_stream_task;
/* First sector of STR/MERGE.STR, the sound of the tower: the base that sound_set_cd_cue_parameters gets there. */
extern int cd_cue_base;
extern SoundTask sound_sequence_task;
/* The +0x0C word is declared on its own on purpose, and only word 0 is used. Declared without a size on
 * purpose to match the original; its real extent is not known. */
extern int sound_stream_task_word[];

/* Three-word sound sequence list state rooted at D_80086CC0. */

#endif
