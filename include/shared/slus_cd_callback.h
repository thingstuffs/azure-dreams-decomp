#ifndef SHARED_SLUS_CD_CALLBACK_H
#define SHARED_SLUS_CD_CALLBACK_H

/* This callback is defined as set_byte_one in src/slus/code.c at
 * 0x8003E140; Control_CD(0xFF) invokes it on a status byte. */
void set_byte_one(unsigned char *flag);

/* Says what AUDIO_PLAY_CD_CUE plays: sectors base_sector + from to base_sector + to; from and to as in shared/disc_layout.h. */
void sound_set_cd_cue_parameters(int attenuation_mode, int base_sector, int channel_and_from, int file_and_to);

#endif
