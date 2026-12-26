#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "sdk/libcd.h"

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

    if ((mix_mode & 0xFF) == 1) {
        audio_enable_mono_mix();
        cd_volume.val0 = cd_volume.val2 = 0x4F;
        cd_volume.val1 = cd_volume.val3 = 0x4F;
        sound_playback_state.flags00 = (sound_playback_state.flags00 & ~SOUND_STEREO) | SOUND_MONO;
    } else {
        audio_disable_mono_mix();
        cd_volume.val0 = cd_volume.val2 = 0x7F;
        cd_volume.val1 = cd_volume.val3 = 0;
        sound_playback_state.flags00 = (sound_playback_state.flags00 & ~SOUND_MONO) | SOUND_STEREO;
    }

    CdMix(&cd_volume);
}
