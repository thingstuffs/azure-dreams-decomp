#include "common.h"
#include "shared/entity_objects.h"
#include "shared/object_node.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/person/motion.h"
#include "town/person/state_updates.h"





/* Fill the position history and set the person to follow it, starting at the player's position raised by one map
 * cell step. */
void init_kewne_follower(TownObjectRecord *object, ObjectPosition *position) {
    NODE_HEADER(object)->update_callback = update_kewne_follower;
    fill_position_history();
    object->work_90 = 0;
    object->state_callback = move_person_toward_sample;
    object->sequence_step = 0;
    position->x.w.i = view_reference_entity.x.w.i;
    position->y.w.i = view_reference_entity.y.w.i;
    position->z.w.i = view_reference_entity.z.w.i - get_map_cell_height_offset(position);
}
