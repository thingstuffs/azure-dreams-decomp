#include "common.h"

#include "town/system/person_idle_dispatch.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/system.h"

/* Store and count a zero-terminated entry list, then initialize the output with a selected entry. */
void set_direction_animations(TownObjectRecord *object, SpriteFrameState *sprite, void **entries) {
    void **entry_end;
    s16 entry_count;

    entry_end = entries;
    object->direction_animations = entry_end;
    entry_count = 0;
    if (*entry_end != 0) {
        do {
            entry_end += 1;
            entry_count++;
        } while (*entry_end != 0);
    }
    object->direction_count = entry_count;
    clear_animation_hold_and_select_sprite_frame(object, sprite, object->direction_animations[quantize_heading_to_sector(object->heading, entry_count)], 0);
    sprite->frame_ticks = 0;
}
