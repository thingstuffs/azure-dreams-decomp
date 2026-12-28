#include "common.h"

#include "engine/resource.h"
#include "engine/effect.h"

/* Starts fade_manager_step_black, which darkens the fade sprite and shrinks it away; a sprite still in neutral color
 * is first set to additive blending. */
void begin_fade_to_black(void) {
    FadeManagerBody *manager = &fade_manager_state;
    SpriteFrameState *state = NODE_HEADER(manager)->sprite;

    if (state->color.c.r == COLOR_NEUTRAL_LEVEL) {
        state->color.c.r = state->color.c.g = state->color.c.b = 0x60;
        state->tpage_abr = BLEND_ADD;
        state->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade_manager_state.step = fade_manager_step_black;
    } else {
        fade_manager_state.step = fade_manager_step_black;
    }

    set_fade_has_source(manager, state);
}
