#include "common.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_delay_views.h"
#include "town/person/motion.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

/* Halves the person's height distance to the player plus town_target_height_offset each tick; when the timer ends,
 * goes on with X and Y. */
void move_person_z_halfway_to_offset_from_player(TownObjectRecord *actor, ObjectPosition *motion) {
    s32 current_z;

    current_z = motion->z.v;
    motion->z.v = current_z + (((view_reference_entity.z.v + town_target_height_offset) - current_z) / 2);
    actor->timer--;
    if (actor->timer <= 0) {
        actor->handler = &move_coordinates_halfway_toward_target;
    }
}
