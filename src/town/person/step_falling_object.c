#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "town/player.h"
#include "town/scene.h"

#include "town/person.h"
#include "town/data.h"
#include "town/person/falling_effect_data.h"

/* Move under gravity. On landing, snap to the ground and decrement the bounce count. If the count is negative,
 * become the eyeglasses item. Otherwise bounce again. */
void step_falling_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 *velocity;

    velocity = falling_object_xy_velocity;
    position->x.v += velocity[0];
    position->y.v += velocity[1];
    position->z.v += position->velocity_z.v;
    if (query_ground_height(position) < position->z.w.i) {
        position->z.w.i = query_ground_height(position);
        object->work_90--;
        if (object->work_90 < 0) {
            unlink_node_if_registered(object);
            init_eye_glasses_town_item(object, position, sprite);
            return;
        }
        set_bounce_velocity(object, position, sprite);
        return;
    }
    add_vertical_gravity(position);
}
