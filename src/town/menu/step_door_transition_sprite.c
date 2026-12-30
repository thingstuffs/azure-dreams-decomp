#include "common.h"
#include "town/menu/motion.h"
#include "town/menu.h"

/* Dims the door transition effect by 4, not below 4, scrolls its texture by one row and draws it. */
void step_door_transition_sprite(struct DoorTransitionEffect *effect, struct ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite) {
    effect->brightness -= 4;
    if (effect->brightness < 4) {
        effect->brightness = 4;
    }
    effect->texture_y = (effect->texture_y + 1) & 0x7F;
    draw_textured_sprite_quad(effect, position);
}
