#include "town/person.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/object_index_slots.h"
#include "town/person/state.h"

/* Clears the slot motion ID, starts the target move, initializes the entries and installs restore_cherrl_tables_after_animation. */
void start_person_move_and_schedule_table_switch(TownObjectRecord *object, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    TownObjectRecord *object_alias;

    object_index_slots[object->slot].motion_id = 0;
    start_person_target_move(object, position, sprite);
    object_alias = object;
    set_direction_animations(object_alias, sprite, update_after_flag_clear_heading_entries);
    object->handler = restore_cherrl_tables_after_animation;
}
