/* Entry points that hand a request to the sound driver. */
#include "common.h"
#include "engine/audio/sequence_control.h"
#include "slus.h"
#include "engine/audio.h"

/* Empty; no call or pointer to it was found. */
void func_8005C980(void) {
}

/* Empty; no call or pointer to it was found. */
void func_8005C988(void) {
}

/* Empty; no call or pointer to it was found. */
void func_8005C990(void) {
}

/* Empty; no call or pointer to it was found. */
void func_8005C998(void) {
}

/* Empty; no call or pointer to it was found. */
void func_8005C9A0(void) {
}

/* Forward two signed halfword values to sound_set_spu_master_volume. */
void set_spu_master_volume_pair(s16 first, s16 second) {
    sound_set_spu_master_volume(first, second);
}

/* Invokes audio_reset_and_release_sequence_banks with no arguments. */
void reset_and_release_audio_sequence_banks(void)
{
    audio_reset_and_release_sequence_banks();
}

/* Forward the low bytes of three values to set_cd_ext_reverb_or_mix. */
void submit_audio_driver_byte_command(s32 first, s32 second, s32 third)
{
    set_cd_ext_reverb_or_mix(first, second, third);
}

/* Forward a byte code and two signed halfword values to set_spu_cd_or_ext_volume. */
void submit_audio_driver_scaled_pair(unsigned char code, short first, short second)
{
    set_spu_cd_or_ext_volume(code, first, second);
}

/* Forward the value as a signed halfword to key_off_all_voices. */
void key_off_all_configured_voices(s32 value)
{
    key_off_all_voices(value);
}
