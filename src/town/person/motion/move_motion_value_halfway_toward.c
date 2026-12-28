#include "common.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_delay_views.h"
#include "town/person/motion.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

/* Move the motion value halfway toward the target sum and switch callbacks when the countdown expires. */
void move_person_z_halfway_to_offset_from_player(TownObjectRecord *actor, ObjectPosition *motion) {
    s32 current_value;

    current_value = motion->z.v;
    motion->z.v = current_value + (((view_reference_entity.z.v + town_target_height_offset) - current_value) / 2);
    actor->timer--;
    if (actor->timer <= 0) {
        actor->handler = &move_coordinates_halfway_toward_target;
    }
}
