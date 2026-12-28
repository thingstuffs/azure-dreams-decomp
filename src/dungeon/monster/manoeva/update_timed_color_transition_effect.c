#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/manoeva.h"

#include "dungeon/data.h"


/* Advances the effect through color fades and animation changes, then marks it complete. */
void update_timed_color_transition_effect(TimedColorTransitionState *state, s32 unused, SpriteFrameState *sprite) {
    ObjectNodeHeader *effect;

    switch (state->phase) {
    case 0:
        sprite->color.c.code++;
        sprite->color.c.r += (COLOR_NEUTRAL_LEVEL - sprite->color.c.r) / sprite->color.c.code;
        sprite->color.c.g += (COLOR_NEUTRAL_LEVEL - sprite->color.c.g) / sprite->color.c.code;
        sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) / sprite->color.c.code;
        if (sprite->color.c.code < 8) {
            break;
        }
        sprite->color.word = COLOR_NEUTRAL;
        state->phase++;
        break;

    case 1:
        sprite->color.c.code--;
        if (sprite->color.c.code != 0) {
            break;
        }
        effect = NODE_HEADER(state);
        unlink_node(effect);
        sprite->clut += CLUT_ROWS(2);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        register_node(effect, project_sprite_chain);
        state->phase++;
        break;

    case 2:
        if (*state->watch != 0x14) {
            break;
        }
        effect = NODE_HEADER(state);
        unlink_node(effect);
        sprite->clut -= CLUT_ROWS(2);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(effect, draw_linked_sprites_with_zero_depth_adjustment);
        sprite->color.c.code = 0;
        state->phase++;
        break;

    case 3:
        if (sprite->color.c.code < 8) {
            sprite->color.c.code++;
            sprite->color.c.r = sprite->color.c.g =
                sprite->color.c.b += -sprite->color.c.b / sprite->color.c.code;
        } else {
            NODE_MARK_REMOVE(state);
            retire_first_tracked_effect_by_owner(NODE_HEADER(state));
        }
        break;
    }

    advance_sprite_animation_and_textures(sprite);
}
