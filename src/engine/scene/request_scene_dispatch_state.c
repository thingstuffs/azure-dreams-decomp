#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/entity.h"
#include "engine/resource.h"
#include "slus.h"
#include "engine/scene/transition_audio_and_timing.h"

/* Ignore requests while the title is queued. Otherwise request the scene and fade the sound unless
 * the scene category stays the same and the music is on hold. */
void request_scene_dispatch_state(s32 requested_state) {
    u16 state_index = requested_state & 0xFFFF;
    DispatchResourceRecord *state_entry = &dispatch_resource_records[state_index];
    s32 current_mode;
    if (runtime_dispatch_state.next_entry == SCENE_TITLE) {
        return;
    }
    if ((state_index == SCENE_TOWN_ENTRY) && (runtime_dispatch_state.mode == SCENE_CATEGORY_DUNGEON)) {
        convert_first_visit_kewne_to_kewne();
    }
    runtime_dispatch_state.transition_requested = 1;
    current_mode = runtime_dispatch_state.mode;
    runtime_dispatch_state.next_entry = requested_state;
    if (current_mode != state_entry->mode) {
        if ((requested_state & 0xFFFF) == SCENE_DUNGEON_RESUME) {
            SD_Call(AUDIO_STOP_EFFECTS);
        }
        scene_music_hold = SCENE_MUSIC_FREE;
    }
    if (scene_music_hold == SCENE_MUSIC_FREE) {
        SD_Call(AUDIO_FADE_ALL);
        drain_audio_commands_and_service_channels();
    }
}
