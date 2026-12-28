#include "common.h"
#include "shared/town_scene_image.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"

/* The scene image's two entry records (include/shared/town_scene_image.h); the entry
 * functions are this image's own code at its 0x80016000 load base. */
const TownSceneEntry scene_image_entry_records[2] __attribute__((aligned(4))) = {
    { TOWN_SCENE_CALL, initialize_scene_object_lists_and_resources, SCRIPT_OP_END_MESSAGE },
    { TOWN_SCENE_CALL, dispatch_current_choice_text, SCRIPT_BYTES(SCRIPT_OP_JUMP_TO_VARIABLE, 15, SCRIPT_OP_END_MESSAGE, 0) },
};
