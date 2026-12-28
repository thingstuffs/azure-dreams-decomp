#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"

/* Count down, then assign the entity's data pointers, create the child object of its variant and apply its normal
 * setup. */
void spawn_attached_variant_on_timeout(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    entity->timer--;
    if (entity->timer <= 0) {
        assign_object_data_pointers(entity);
        create_and_invoke_render_object(entity, entity->variant);
        reset_person_animation_and_script_handler(entity, position, sprite);
    }
}
