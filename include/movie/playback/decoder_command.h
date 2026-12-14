#ifndef INCLUDE_MOVIE_PLAYBACK_DECODER_COMMAND_H
#define INCLUDE_MOVIE_PLAYBACK_DECODER_COMMAND_H

#include "common.h"

s32 read_decoder_word_count(u16 *command);

void configure_decoder_command_flags(u32 *, s32);
s32 register_mode_one_callback(void (*)(void));
void request_decoder_output_dma(s32, u32);
void set_movie_decode_mode(s32);

#endif
