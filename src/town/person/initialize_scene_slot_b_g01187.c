/* Initializers for eight people who share one set of tables. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/initialize_scene_slot_b_g01187.h"
#include "shared/sprite_frame_state.h"

/* Registers the object as TOWN_PERSON_UNCLE using the four local setup tables. */
void init_uncle_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_UNCLE, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/* Registers the object as TOWN_PERSON_MASTER using the four local setup tables. */
void init_master_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_MASTER, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/* Registers the object as TOWN_PERSON_ISSAC using the four local setup tables. */
void init_issac_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_ISSAC, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/* Registers the object as TOWN_PERSON_BIG_BROTHER using the four local setup tables. */
void init_big_brother_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/* Registers the object as TOWN_PERSON_POP using the four local setup tables. */
void init_pop_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_POP, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/* Registers the object as TOWN_PERSON_TONKA using the four local setup tables. */
void init_tonka_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_TONKA, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_HUSH with shared tables, sets the sprite palette to 0x240 and
 * clears SPRITE_OWN_CLUT.
 */
void init_hush_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUSH, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists,
                  uncle_group_descriptor);
    sprite->clut = CLUT_ROWS(9);
    sprite->flags &= ~SPRITE_OWN_CLUT;
}

/* Registers the object as TOWN_PERSON_MAN using the four local setup tables. */
void init_man_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_MAN, uncle_group_state_handlers, uncle_group_script_action_handlers, uncle_group_animation_lists, uncle_group_descriptor);
}
