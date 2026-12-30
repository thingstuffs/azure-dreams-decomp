/* Initializers for eight people who share one set of tables. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/init_uncle_group.h"
#include "shared/sprite_frame_state.h"

/* Registers Uncle with the shared uncle_group tables. */
void init_uncle_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_UNCLE, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/* Registers Master with Uncle's tables. */
void init_master_person(TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_MASTER, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/* Registers Issac with Uncle's tables. */
void init_issac_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_ISSAC, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/* Registers Big Brother with Uncle's tables. */
void init_big_brother_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/* Registers Pop with Uncle's tables. */
void init_pop_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_POP, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/* Registers Tonka with Uncle's tables. */
void init_tonka_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_TONKA, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_HUSH with shared tables, sets the sprite palette to 0x240 and
 * clears SPRITE_OWN_CLUT.
 */
void init_hush_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUSH, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
    sprite->clut = CLUT_ROWS(9);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}

/* Registers Man with Uncle's tables. */
void init_man_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_MAN, uncle_group_state_handlers,
                                     uncle_group_script_action_handlers, uncle_group_animation_lists,
                                     uncle_group_descriptor);
}
