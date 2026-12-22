#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/event/state.h"
#include "town/event.h"
#include "town/data.h"


/* Sets up an object's resource tables and associated state. */
void initialize_object_resource_tables(TownObjectRecord *object, ObjectPosition *init_arg, SpriteFrameState *state) {
    state->source = town_object_resource_sprite_commands;
    *(void **)((u8 *)object + 0x80) = town_object_script_descriptor;
    init_scene_list_node(&object->collider.head, init_arg, &town_object_resource_table);
    initialize_optional_object_state(object, init_arg, state, town_object_alt_state_handlers);
}
