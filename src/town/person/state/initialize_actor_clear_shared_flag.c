#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person.h"

#include "town/person/object/initialize_object_entries_api.h"          /* extern */
#include "shared/object_node.h"
#include "town/person/action_heading_tables.h"


/* Initialize the actor, clear the shared flag, and set its handler and counter. */
void initialize_actor_clear_shared_flag(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries((actor), sprite, D_800D5360);
    D_80082710 = 0;
    actor->handler = &apply_setup_on_timeout_variant_1;
    actor->timer = 0x15;
}
