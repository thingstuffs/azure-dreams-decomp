#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person/object_slots.h"
#include "town/person/animation_list_and_descriptor_switches.h"
#include "town/person.h"
#include "town/person/object.h"

#include "town/data.h"

/* Sets up TOWN_PERSON_FUR with its handlers and tables, gives it owner_followed_heading_entries as animations and
 * creates a sprite that follows it. */
void init_fur_with_follower_sprite(TownObjectRecord *object, ObjectPosition *position,
                                   struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_FUR, fur_state_handlers, fur_script_action_handlers,
                                     fur_animation_lists, fur_descriptor);
    use_followed_sprite_animations(object, position, sprite);
    create_owner_following_sprite(object);
}
