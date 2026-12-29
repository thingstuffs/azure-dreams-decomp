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


/* Fades the sprite in, shows it opaque in another palette until the watched value reaches 0x14, then fades it out
 * and removes it. */
void update_timed_color_transition_effect(TimedColorTransitionState *body, s32 unused, SpriteFrameState *sprite) {
    ObjectNodeHeader *effect;

    switch (body->phase) {
    case 0:
        sprite->color.c.code++;
        sprite->color.c.r += (COLOR_NEUTRAL_LEVEL - sprite->color.c.r) / sprite->color.c.code;
        sprite->color.c.g += (COLOR_NEUTRAL_LEVEL - sprite->color.c.g) / sprite->color.c.code;
        sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) / sprite->color.c.code;
        if (sprite->color.c.code < 8) {
            break;
        }
        sprite->color.word = COLOR_NEUTRAL;
        body->phase++;
        break;

    case 1:
        sprite->color.c.code--;
        if (sprite->color.c.code != 0) {
            break;
        }
        effect = NODE_HEADER(body);
        unlink_node(effect);
        sprite->clut += CLUT_ROWS(2);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        register_node(effect, project_sprite_chain);
        body->phase++;
        break;

    case 2:
        if (*body->watch != 0x14) {
            break;
        }
        effect = NODE_HEADER(body);
        unlink_node(effect);
        sprite->clut -= CLUT_ROWS(2);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(effect, draw_linked_sprites_with_zero_depth_adjustment);
        sprite->color.c.code = 0;
        body->phase++;
        break;

    case 3:
        if (sprite->color.c.code < 8) {
            sprite->color.c.code++;
            sprite->color.c.r = sprite->color.c.g =
                sprite->color.c.b += -sprite->color.c.b / sprite->color.c.code;
        } else {
            NODE_MARK_REMOVE(body);
            retire_first_tracked_effect_by_owner(NODE_HEADER(body));
        }
        break;
    }

    advance_sprite_animation_and_textures(sprite);
}
