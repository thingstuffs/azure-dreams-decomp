#include "common.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "town/map/animation.h"
#include "engine/node.h"
#include "town/map.h"



/* Create a rain spawner with the view reference as its origin, the supplied Y range and intensity 6. */
void town_rain_in(s16 base_y, s16 span_y) {
    u16 origin_z;
    TownMapSpawnState *spawner;
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = spawn_rain_streaks;
        spawner = NODE_BODY(object);
        spawner->origin_x = view_reference_entity.x.w.i;
        spawner->origin_y = view_reference_entity.y.w.i;
        origin_z = view_reference_entity.z.w.i;
        spawner->base_y = base_y;
        spawner->span_y = span_y;
        spawner->rain_intensity = 6;
        spawner->origin_z = origin_z;
    }
}
