#include "common.h"
#include "town/menu/motion.h"
#include "town/menu.h"

/* Decrease the value with a floor of four, advance the cyclic counter, and update the record. */
void step_door_transition_sprite(struct DoorTransitionEffect *effect, struct ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    effect->brightness -= 4;
    if ((s16)effect->brightness < 4) {
        effect->brightness = 4;
    }
    effect->texture_y = (effect->texture_y + 1) & 0x7F;
    draw_textured_sprite_quad(effect, position);
}
