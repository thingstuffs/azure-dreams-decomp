#include "common.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"

/* Returns scene_shared_entry_buffer, an event script that holds only the end of the message. */
void *get_shared_entry_buffer(struct SceneObjectSet *unused_set, s32 unused_choice, s32 unused_slot) {
    return scene_shared_entry_buffer;
}
