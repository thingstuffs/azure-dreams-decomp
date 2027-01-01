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
void display_speaker_name_plate(AttachedMessageWindowBody *window) {
    u8 speaker_id;
    u8 *speaker_name;
    SpeakerSoundEntry *speaker_resource_state;

    speaker_id = window->owner->speaker_id;
    if (speaker_id == 0) {
        return;
    }
    window->speaker_id = speaker_id;
    fill_vram_rect(window->head.draw.textured.page.x, window->head.draw.textured.page.y, 48, 16, 0, 0, 0);
    speaker_name = get_speaker_name(window->speaker_id);
    draw_glyph_row(window->head.draw.textured.page.x, window->head.draw.textured.page.y, 1, speaker_name);
    speaker_resource_state = find_speaker_resource_state(window->speaker_id);
    if (speaker_resource_state != NULL) {
        window->speaker_resource_index = speaker_resource_state->current;
        if (has_speaker_resource_data(window->speaker_id, window->speaker_resource_index) != 0) {
            speaker_resource_state->current = speaker_resource_state->fallback;
            clear_fade_manager();
            window->upload_delay = 1;
            window->handler = activate_delayed_window_resource;
            return;
        }
    }
    window->handler = grow_window_extent_to_limit;
}
