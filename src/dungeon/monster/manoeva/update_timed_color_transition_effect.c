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

/* Bring the sprite to neutral colour and show it opaque in the other palette until the watched value equals 0x14.
 * Restore translucency, black it out on the next tick and remove it after the delay. */
void update_timed_color_transition_effect(TimedColorTransitionState *body, s32 unused, SpriteFrameState *sprite) {
    ObjectNodeHeader *effect;

    switch (body->phase) {
    case MANOEVA_TINT_TO_NEUTRAL:
        sprite->color.c.cd++;
        sprite->color.c.r += (COLOR_NEUTRAL_LEVEL - sprite->color.c.r) / sprite->color.c.cd;
        sprite->color.c.g += (COLOR_NEUTRAL_LEVEL - sprite->color.c.g) / sprite->color.c.cd;
        sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) / sprite->color.c.cd;
        if (sprite->color.c.cd < 8) {
            break;
        }
        sprite->color.word = COLOR_NEUTRAL;
        body->phase++;
        break;

    case MANOEVA_TINT_WAIT_FOR_PALETTE_SWITCH:
        sprite->color.c.cd--;
        if (sprite->color.c.cd != 0) {
            break;
        }
        effect = NODE_HEADER(body);
        unlink_node(effect);
        sprite->clut += CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        register_node(effect, project_sprite_chain);
        body->phase++;
        break;

    case MANOEVA_TINT_WAIT_FOR_WATCH_VALUE:
        if (*body->watch != 0x14) {
            break;
        }
        effect = NODE_HEADER(body);
        unlink_node(effect);
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(effect, draw_linked_sprites_with_zero_depth_adjustment);
        sprite->color.c.cd = 0;
        body->phase++;
        break;

    case MANOEVA_TINT_BLACKOUT:
        if (sprite->color.c.cd < 8) {
            sprite->color.c.cd++;
            sprite->color.c.r = sprite->color.c.g =
                sprite->color.c.b += -sprite->color.c.b / sprite->color.c.cd;
        } else {
            NODE_MARK_REMOVE(body);
            retire_first_tracked_effect_by_owner(NODE_HEADER(body));
        }
        break;
    }

    advance_sprite_animation_and_textures(sprite);
}
