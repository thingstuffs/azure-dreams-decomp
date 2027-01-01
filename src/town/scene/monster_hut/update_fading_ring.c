#include "town/menu/motion.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/menu.h"

/* Grow the menu ring, shade it by the time left and draw it, or mark it for removal once the timer runs out. */
void update_fading_ring(MenuRingAnimationState *obj, struct ObjectPosition *center) {
    obj->timer--;
    if (obj->timer < 0) {
        NODE_MARK_REMOVE(obj);
        return;
    }

    obj->lit_radius += obj->lit_radius_step;
    obj->black_radius += obj->black_radius_step;
    obj->lit_radius_step -= 16;
    obj->shade = (obj->timer * COLOR_CHANNEL_MAX) / 20;
    draw_fading_ring(center, obj->lit_radius, obj->black_radius, obj->shade);
}
