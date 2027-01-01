#include "shared/runtime_dispatch.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "slus/animation_tick_data.h"

#include "frontend/libcard/save_slot_files.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard.h"
#include "slus.h"
#include "frontend/card.h"

/* Leave the card screens: close the card events, restore animation speed and the timer event, resume town audio or
 * drop the music hold, and unlock scene reset. */
void card_boot_close_events_and_resume_timer(void) {
    animation_tick_scale = ANIMATION_TWO_FIELDS;
    card_boot_close_events();
    open_timer_2_update_event();
    if (runtime_dispatch_state.mode == SCENE_CATEGORY_TOWN) {
        SD_Call(AUDIO_PLAY_SEQUENCE);
    } else {
        scene_music_hold = SCENE_MUSIC_FREE;
    }
    runtime_dispatch_state.control_flags &= (0xFF & ~SCENE_RESET_LOCKED);
}
