#include "common.h"
#include "town/scene/event.h"
#include "town/scene/event_buffer_data.h"

/* Returns the script in scene_event_buffer, whatever the choice. */
u8 *get_event_data_pointer(struct SceneObjectSet *unused_set, s32 unused_choice, s32 unused_slot) {
    return scene_event_buffer;
}
