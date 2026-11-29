#include "common.h"
#include "town/person/object_setup.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "engine/menu.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/event/state.h"


/* Initializes the state value and sets up the context using common_object_bounds. */
void initialize_reaction_context(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *state) {
    state->source = lookup_item_category_mapped_value(4, 1);
    init_scene_node_mode_3(object, position, &common_object_bounds);
    initialize_optional_object_state(object, position, state, 0);
}
