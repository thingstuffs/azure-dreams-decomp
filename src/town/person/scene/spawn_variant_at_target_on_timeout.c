#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"

/* Count down, then create the actor's variant object at its target and apply the normal setup. */
void spawn_variant_at_target_on_timeout(TownObjectRecord *actor, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite) {
    actor->timer--;
    if (actor->timer <= 0) {
        set_person_town_slot_8_tables(actor);
        create_variant_object((s8)actor->variant, actor->target_x, actor->target_y);
        reset_person_animation_and_script_handler(actor, position, sprite);
    }
}
