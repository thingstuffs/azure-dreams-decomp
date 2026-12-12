#include "town/person/slot_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"
extern M2C_UNK town_slot_8_variant_animation_tables;
extern M2C_UNK town_slot_8_variant_descriptor;
extern M2C_UNK town_slot_8_variant_state_handlers;
extern M2C_UNK town_slot_8_variant_indexed_handlers;



/* Initialize the object with resource 8 and apply its stored variant. */
void initialize_variant_object(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *object = body;

    register_object_slot_with_tables(object, 8, &town_slot_8_variant_state_handlers, &town_slot_8_variant_indexed_handlers, &town_slot_8_variant_animation_tables, &town_slot_8_variant_descriptor);
    create_and_invoke_render_object(object, object->variant);
}
