/* Actor slot render state. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/init_hunters_53_55_bet_and_nicos_dad.h"
#include "shared/sprite_frame_state.h"

/* Register Hunter 53 with the tables shared by Hunter 55, Bet and Nico's dad. */
void init_hunter_53_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_53, town_slots_28_49_53_55_state_handlers,
                                     town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables,
                                     town_slots_28_49_53_55_descriptor);
}

/* Register Hunter 55 with the tables shared by Hunter 53, Bet and Nico's dad. */
void init_hunter_55_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_55, town_slots_28_49_53_55_state_handlers,
                                     town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables,
                                     town_slots_28_49_53_55_descriptor);
}

/* Register Bet with the tables shared by Hunters 53 and 55 and Nico's dad. */
void init_bet_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BET, town_slots_28_49_53_55_state_handlers,
                                     town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables,
                                     town_slots_28_49_53_55_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_NICOS_DAD with shared tables, sets the sprite palette to 0x240 and
 * clears SPRITE_OWN_CLUT.
 */
void init_nicos_dad_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_NICOS_DAD, town_slots_28_49_53_55_state_handlers,
                                     town_slots_28_49_53_55_indexed_handlers, town_slots_28_49_53_55_animation_tables,
                                     town_slots_28_49_53_55_descriptor);
    sprite->clut = CLUT_ROWS(9);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}
