#include "common.h"

#include "engine/audio.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/object.h"
#include "engine/resource.h"
#include "engine/window.h"
#include "engine/window/message.h"
#include "engine/window/attached_message_window.h"

/* Draw a speaker name onto the dialogue name plate and select the window's next state callback. */
void display_speaker_name_plate(AttachedMessageWindowBody *state) {
    u8 speaker_id;
    s32 display_value;
    SpeakerSoundEntry *sound_entry;

    speaker_id = state->owner->camera_target_slot;
    if (speaker_id == 0) {
        return;
    }
    state->speaker_id = speaker_id;
    fill_vram_rect(state->draw.textured.page.x, state->draw.textured.page.y, 0x30, 0x10, 0, 0, 0);
    display_value = (s32)get_speaker_name(state->speaker_id);
    draw_glyph_row(state->draw.textured.page.x, state->draw.textured.page.y, 1, display_value);
    sound_entry = find_sound_table_entry(state->speaker_id);
    if (sound_entry != 0) {
        state->speaker_resource_index = sound_entry->current;
        if (has_table_entry(state->speaker_id, state->speaker_resource_index) != 0) {
            sound_entry->current = sound_entry->fallback;
            clear_fade_manager();
            state->counter = 1;
            state->handler = activate_delayed_window_resource;
            return;
        }
    }
    state->handler = grow_window_extent_to_limit;
}
