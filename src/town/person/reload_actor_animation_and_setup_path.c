#include "common.h"

#include "town/person/state_updates.h"
#include "town/person/object/set_direction_animations.h"
#include "town/person.h"
#include "town/person/object.h"

/* Restarts the person's first animation and installs forward_to_select_setup_path. */
void reload_actor_animation_and_setup_path(TownObjectRecord *object, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, *object->animation_tables.lists);
    object->state_callback = forward_to_select_setup_path;
}
