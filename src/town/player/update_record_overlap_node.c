#include "common.h"
#include "town/system/collision/motion_list_colliders.h"
#include "town/player.h"
#include "town/scene.h"

/* Updates the record's overlap link using find_overlapping_active_node. */
void update_record_overlap_node(SceneCollider *collider) {
    collider->selected = find_overlapping_active_node(collider);
}
