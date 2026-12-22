#include "common.h"
#include "town/menu.h"
#include "town/menu/motion.h"

/* Initialize state values and install the next handler. */
void initialize_animated_menu_ring(MenuRingAnimationState *ring, struct ObjectPosition *unused_position) {
    ring->delta_a = 0xC0;
    ring->delta_b = 0x60;
    ring->timer = 0x14;
    ring->radius_a = 0;
    ring->radius_b = 0;
    ring->update = &tick_menu_motion_fade;
}
