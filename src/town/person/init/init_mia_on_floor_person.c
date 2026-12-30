#include "shared/town_person_ids.h"
#include "town/scene/object.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/person/object_slots.h"
#include "town/scene/object_slots.h"

void init_mia_on_floor_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_MIA, town_slot_10_state_handlers,
                                     town_slot_10_indexed_handlers, town_slot_10_animation_tables,
                                     &town_slot_10_descriptor);
}
