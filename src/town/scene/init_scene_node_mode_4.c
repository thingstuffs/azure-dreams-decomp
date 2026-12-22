#include "common.h"
#include "town/scene/list_setup.h"
#include "town/scene.h"



/*
 * Initializes the scene-list record with the supplied values and sets its mode byte at offset 0x14
 * to 4.
 */
void init_scene_node_mode_4(TownObjectRecord *record, struct ObjectPosition *position, struct CollisionBounds *bounds) {
    init_scene_list_node(record, position, bounds);
    record->scene_mode = 4;
}
