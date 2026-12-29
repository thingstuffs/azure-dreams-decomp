#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/node/allocation.h"
#include "dungeon/system.h"
#include "shared/audio_commands.h"


/* Creates a timed view color flash with the supplied payload, plays a sound when the event flag is set, and counts a pending action. */
void create_view_color_flash(s32 target_color, s16 with_sound) {
    ObjectNodeHeader *object;
    ViewColorFlashState *flash;

    object = allocate_list_node(NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        flash = NODE_BODY(object);
        flash->frames_remaining = 0x20;
        object->update_callback = &tick_view_color_flash;
        flash->target.word = target_color;
        if (with_sound != 0) {
            play_sound_if_enabled(AUDIO_ITEM_EFFECT_OR_BOUNCE);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
