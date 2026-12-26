/* Actor slot render state. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/actor_slot_render_state_g00667.h"
#include "shared/sprite_frame_state.h"

/* Registers the object as TOWN_PERSON_HUNTER_53 using the four local setup tables. */
void init_hunter_53_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_53, town_slots_28_49_53_55_state_handlers, town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables, town_slots_28_49_53_55_descriptor);
}

/* Registers the object as TOWN_PERSON_HUNTER_55 using the four local setup tables. */
void init_hunter_55_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_55, town_slots_28_49_53_55_state_handlers, town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables, town_slots_28_49_53_55_descriptor);
}

/* Registers the object as TOWN_PERSON_BET using the four local setup tables. */
void init_bet_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_BET, town_slots_28_49_53_55_state_handlers, town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables, town_slots_28_49_53_55_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_NICOS_DAD with shared tables, sets the sprite palette to 0x240 and
 * clears SPRITE_OWN_CLUT.
 */
void init_nicos_dad_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NICOS_DAD, town_slots_28_49_53_55_state_handlers, town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables,
                  town_slots_28_49_53_55_descriptor);
    sprite->clut = CLUT_ROWS(9);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
