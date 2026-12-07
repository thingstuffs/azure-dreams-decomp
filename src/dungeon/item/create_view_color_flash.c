#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/node/allocation.h"
#include "dungeon/system.h"

#ifndef NULL
#define NULL 0
#endif

/* Creates a timed view color flash with the supplied payload, plays a sound when the event flag is set, and counts a pending action. */
void create_view_color_flash(s32 payload, s16 trigger_event) {
    ObjectNodeHeader *object;
    ViewColorFlashState *state;
    s16 held_event = trigger_event;

    object = (ObjectNodeHeader *)allocate_list_node(0x200, &scene_object_list_anchor.next);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->frames_remaining = 0x20;
        object->update_callback = &tick_view_color_flash;
        state->target.word = payload;
        if ((held_event << 0x10) != 0) {
            play_sound_if_enabled(0x501);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count =
            (u16)(g_dungeon_status.activity_counts.parts.pending_action_count + 1);
    }
}
