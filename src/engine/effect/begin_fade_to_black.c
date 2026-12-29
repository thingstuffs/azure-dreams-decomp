#include "common.h"

#include "engine/resource.h"
#include "engine/effect.h"

/* Starts fade_manager_step_black, which darkens the fade sprite and shrinks it away; a sprite still in neutral color
 * is first set to additive blending. */
void begin_fade_to_black(void) {
    FadeManagerBody *manager = &fade_manager_state;
    SpriteFrameState *sprite = NODE_HEADER(manager)->sprite;

    if (sprite->color.c.r == COLOR_NEUTRAL_LEVEL) {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x60;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade_manager_state.step = fade_manager_step_black;
    } else {
        fade_manager_state.step = fade_manager_step_black;
    }

    set_fade_has_source(manager, sprite);
}
