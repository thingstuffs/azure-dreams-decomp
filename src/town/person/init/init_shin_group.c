/* Initializers for six people who share one set of tables. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/init_shin_group.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

void init_shin_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_SHIN, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}

void init_pen_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_PEN, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}

void init_wotta_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_WOTTA, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}

void init_little_brother_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_LITTLE_BROTHER, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}

void init_narrator_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_NARRATOR, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}

void init_butler_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_BUTLER, shin_group_state_handlers,
                                     shin_group_script_action_handlers, shin_group_animation_lists,
                                     shin_group_descriptor);
}
