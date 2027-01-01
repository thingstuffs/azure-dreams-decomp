/* Mono and stereo settings for CD mixing and voice panning. */
#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "sdk/libcd.h"
#include "slus/data.h"

/* CD attenuator-volume struct, matches libcd.h CdlATV. */
typedef struct CdlATV {
    u8 val0;
    u8 val1;
    u8 val2;
    u8 val3;
} CdlATV;

/* Applies the selected CD-audio mix and updates the corresponding status flags. */
void set_cd_audio_mix_mode(s32 mix_mode) {
    CdlATV cd_volume;

    if ((mix_mode & 0xFF) == AUDIO_SET_MONO) {
        audio_enable_mono_mix();
        cd_volume.val0 = cd_volume.val2 = 0x4F;
        cd_volume.val1 = cd_volume.val3 = 0x4F;
        sound_playback_state.playback_flags = (sound_playback_state.playback_flags & ~SOUND_STEREO) | SOUND_MONO;
    } else {
        audio_disable_mono_mix();
        cd_volume.val0 = cd_volume.val2 = 0x7F;
        cd_volume.val1 = cd_volume.val3 = 0;
        sound_playback_state.playback_flags = (sound_playback_state.playback_flags & ~SOUND_MONO) | SOUND_STEREO;
    }

    CdMix(&cd_volume);
}

/* Clear the global byte flag. */
void audio_disable_mono_mix(void) {
    audio_force_center_pan[0] = 0;
}

/* Enables audio_force_center_pan and returns one. */
int audio_enable_mono_mix(void) {
    unsigned char *flag = &audio_force_center_pan[0];
    int enabled = 1;
    *flag = enabled;
    return enabled;
}
