#ifndef SHARED_SOUND_STATE_H
#define SHARED_SOUND_STATE_H
#include "shared/sound_volume.h"
extern SoundPlaybackState sound_playback_state;
extern SoundTask sound_stream_task;
/* First sector of STR/MERGE.STR, the sound of the tower: the base that sound_set_cd_cue_parameters gets there. */
extern int cd_cue_base;
extern SoundTask sound_sequence_task;
/* The +0x0C word is declared on its own on purpose, and only word 0 is used. Declared without a size on
 * purpose to match the original; its real extent is not known. */
extern int sound_stream_ramp_mode[];

#endif
