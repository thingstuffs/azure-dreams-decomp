/* Switch the person's animation lists and check whether both the first list and the descriptor use the followed
 * sprite's headings. */
#include "town/person/animation_list_and_descriptor_switches.h"
#include "town/person.h"

void use_followed_sprite_animations(TownObjectRecord *object, ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite) {
    *object->animation_tables.lists = owner_followed_heading_entries;
    object->descriptor->entries[1] = owner_followed_heading_entries;
}

/* Replaces the person's first animation list and entry 1 of its descriptor with
 * fur_sweeping_animation_entries. */
void set_linked_data_pointers_variant_2(TownObjectRecord *object) {
    *object->animation_tables.lists = fur_sweeping_animation_entries;
    object->descriptor->entries[1] = fur_sweeping_animation_entries;
}

/* Makes person_linked_field_descriptor_entries the animations that reset_person_animation_and_script_handler gives the person. */
void set_linked_data_field_pointer(TownObjectRecord *object) {
    object->descriptor->entries[1] = person_linked_field_descriptor_entries;
}

/* Check whether both actor data references match owner_followed_heading_entries. */
s32 check_actor_uses_owner_followed_headings(TownObjectRecord *actor) {
    TownAnimationSource *data_addr;

    data_addr = *actor->animation_tables.lists;
    if ((data_addr == owner_followed_heading_entries) &&
        (actor->descriptor->entries[1] == data_addr)) {
        return 1;
    }
    return 0;
}
