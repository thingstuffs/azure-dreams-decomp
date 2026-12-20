#include "town/person/object_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"






/* Initializes the object with configuration 0x4F and sets its state values. */
void initialize_scene_slot_79(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *stateValues) {
    register_object_slot_with_tables(object, 0x4F, town_slot_45_shared_state_handlers, town_slot_45_shared_indexed_handlers, town_slot_45_shared_animation_tables, town_slot_45_shared_descriptor);
    stateValues->clut = 3;
    object->bounds_index = 2;
}
