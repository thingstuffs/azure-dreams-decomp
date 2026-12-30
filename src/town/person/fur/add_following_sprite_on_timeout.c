#include "common.h"
#include "town/person/animation_list_and_descriptor_switches.h"
#include "town/person.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Count down, then switch to the followed-owner animations, create the sprite that follows the person and apply the
 * normal setup. */
void add_following_sprite_on_timeout(TownObjectRecord *object, ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        use_followed_sprite_animations(object, position, sprite);
        create_owner_following_sprite(object);
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
