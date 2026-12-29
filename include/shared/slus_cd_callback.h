#ifndef SHARED_SLUS_CD_CALLBACK_H
#define SHARED_SLUS_CD_CALLBACK_H

/* This callback is defined as set_byte_one in src/engine/cd/cd_command_queue.c at
 * 0x8003E140; Control_CD(0xFF) invokes it on a status byte. */
void set_byte_one(unsigned char *flag);

/* Says what AUDIO_PLAY_CD_CUE plays: sectors base_sector + from - 32 to base_sector + to + 32. from is the low 24 bits
 * of channel_and_from and to those of file_and_to; the top bytes are the XA channel and file (shared/disc_layout.h). */
void sound_set_cd_cue_parameters(int attenuation_mode, int base_sector, int channel_and_from, int file_and_to);

/* The first argument to sound_set_cd_cue_parameters selects the initial CD stream level. */
enum CdCueAttenuation {
    CD_CUE_FULL_LEVEL = 0, /* Start the stream at the normal full level before applying the user's volume setting */
    CD_CUE_REDUCED_LEVEL = 1, /* Start the stream at a reduced level before applying the user's volume setting */
};

#endif
