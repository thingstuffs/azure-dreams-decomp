/* Recovered retail twin. */
#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/event/state.h"
#include "town.h"
#include "town/data.h"

extern s32 common_object_state_handlers[];
extern s32 D_800D0710[];
extern s32 D_800F8C80[];

/*
 * Sets state data D_800F8C80 and object data D_800D0710, initializes the town resource table
 * entries, and binds optional state common_object_state_handlers.
 */
void initialize_object_resources_and_state(TownObjectRecord *object, ObjectPosition *init_arg, SpriteFrameState *state) {
    state->source = D_800F8C80;
    object->animation_tables.as_pv = D_800D0710;
    init_scene_list_node(object, init_arg, &town_object_resource_table);
    initialize_optional_object_state(object, init_arg, state, common_object_state_handlers);
}
