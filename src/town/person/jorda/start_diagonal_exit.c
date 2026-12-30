#include "common.h"
#include "town/person/object_setup.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/state.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/action_heading_tables.h"
#include "town/data.h"

/* Set directional animations and start a 40-tick diagonal exit toward decreasing X and increasing Y. */
void start_diagonal_exit(TownObjectRecord *actor, struct ObjectPosition *unused_position,
                         struct SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, person_two_value_adjust_entries);
    actor->timer = 40;
    actor->handler = &drift_act_jorda_until_expiry;
}
