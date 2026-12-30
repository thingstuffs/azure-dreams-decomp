#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person/object_slot_context_g00665.h"

/* Registers the object as TOWN_PERSON_PATTY with its tables and creates the sprite object of its variant. */
void init_patty_carrying_person(TownObjectRecord *body, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(body, TOWN_PERSON_PATTY, town_slot_8_variant_state_handlers,
                                     town_slot_8_variant_indexed_handlers, town_slot_8_variant_animation_tables,
                                     &town_slot_8_variant_descriptor);
    create_and_invoke_render_object(body, body->variant);
}
