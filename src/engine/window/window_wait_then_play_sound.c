#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"
#include "engine/window.h"
#include "engine/window/message.h"
#include "engine/window/attached_message_window.h"

/* Count down, activate the speaker's graphics resource, and advance the handler. */
void activate_delayed_window_resource(AttachedMessageWindowBody *window) {
    u16 counter;

    counter = window->counter;
    counter--;
    window->counter = counter;
    if ((s16)counter < 0) {
        activate_resource_and_upload(window->speaker_id, window->speaker_resource_index);
        initialize_shared_sprite_fade_display();
        window->handler = grow_window_extent_to_limit;
    }
}
