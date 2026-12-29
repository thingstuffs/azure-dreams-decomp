#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "slus/data.h"
#include "slus.h"

/* Initializes audio subsystems, buffers, and playback defaults. */
void init_audio_subsystem(void) {
    audio_reset_sequence_subsystem();
    set_audio_timer_state(1);
    set_audio_entry_count(SPU_VOICE_COUNT);
    noop_audio_init_hook(audio_init_hook_data, 1, 1);
    set_sound_flag_update_suppression(0);
    set_spu_reverb_mode(SPU_REV_MODE_STUDIO_C);
    SpuClearReverbWorkArea(SPU_REV_MODE_STUDIO_C);
    enable_spu_reverb();
    set_reverb_depth(0x3C, 0x3C);
    sound_set_spu_master_volume(AUDIO_LEVEL_MAX, AUDIO_LEVEL_MAX);
    set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, 0);
    set_spu_cd_or_ext_volume(AUDIO_INPUT_CD, 0, 0);
    set_cd_audio_mix_mode(AUDIO_SET_STEREO);
    reset_audio_status();
    init_audio_staging_buffers();
    clear_audio_command_queue();
    service_audio_timer_callback();
}
