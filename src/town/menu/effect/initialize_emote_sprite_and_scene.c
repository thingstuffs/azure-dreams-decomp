#include "common.h"
#include "slus.h"
#include "town/menu/object_setup.h"
#include "town/event/object_setup.h"
#include "town/scene/list_setup.h"

#include "town/data.h"
#include "shared/sprite_source.h"
#include "town/event/state.h"
#include "town/data.h"
#include "town/menu/effect.h"

/* Select the first emote sprite, add its collider to the scene using flat_object_bounds and install the common
 * state handlers. */
void initialize_emote_sprite_and_scene(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &emote_sprite_entries, 0);
    init_scene_list_node(&object->collider.head, position, &flat_object_bounds);
    initialize_optional_object_state(object, position, sprite, common_object_state_handlers);
}
