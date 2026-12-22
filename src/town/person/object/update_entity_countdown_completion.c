#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"

/* Decrement the entity countdown and run its completion handlers when it expires. */
void update_entity_countdown_completion(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    entity->timer--;
    if ((s16)entity->timer <= 0) {
        assign_object_data_pointers(entity);
        create_and_invoke_render_object(entity, entity->variant);
        apply_object_setup_and_update(entity, position, sprite);
    }
}
