#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/person/object/initialize_object_entries_api.h"

/* Start circling: load the moving animations and run update_object_orbit_and_timer with size 80 for 210 ticks. */
void initialize_orbiting_object(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, moving_reaction_entries);
    object->state_callback = &update_object_orbit_and_timer;
    object->origin_x = 0x50;
    object->timer = 0xD2;
}
