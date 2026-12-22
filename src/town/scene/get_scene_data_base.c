#include "common.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"

/* Return the base address of library_repeat_entry_script. */
u8 *get_scene_data_base(void) {
    return library_repeat_entry_script;
}
