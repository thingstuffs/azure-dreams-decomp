#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/node/allocation.h"
#include "dungeon/system.h"


/* Creates a timed view color flash with the supplied payload, plays a sound when the event flag is set, and counts a pending action. */
void create_view_color_flash(s32 payload, s16 trigger_event) {
    ObjectNodeHeader *object;
    ViewColorFlashState *state;

    object = allocate_list_node(NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->frames_remaining = 0x20;
        object->update_callback = &tick_view_color_flash;
        state->target.word = payload;
        if (trigger_event != 0) {
            play_sound_if_enabled(0x501);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
