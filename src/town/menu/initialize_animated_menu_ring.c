#include "common.h"
#include "town/menu.h"
#include "town/menu/motion.h"

/* Set the ring's growth rates, a 20-tick timer and zero radii, and install update_fading_ring. */
void initialize_fading_ring(MenuRingAnimationState *ring, struct ObjectPosition *unused_position) {
    ring->delta_a = 0xC0;
    ring->delta_b = 0x60;
    ring->timer = 0x14;
    ring->radius_a = 0;
    ring->radius_b = 0;
    ring->update = &update_fading_ring;
}
