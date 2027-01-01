#include "common.h"
#include "town/menu.h"
#include "town/menu/motion.h"

/* Set the ring's growth rates, a 20-tick timer and zero radii, and install update_fading_ring. */
void init_fading_ring(MenuRingAnimationState *ring, struct ObjectPosition *unused_position) {
    ring->lit_radius_step = 0xC0;
    ring->black_radius_step = 0x60;
    ring->timer = 20;
    ring->lit_radius = 0;
    ring->black_radius = 0;
    ring->update = &update_fading_ring;
}
