#include "shared/object_node.h"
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
void update_timed_color_transition_effect(TimedColorTransitionState *state, s32 unused, SpriteFrameState *render_data) {
    ObjectNodeHeader *effect;

    switch (state->phase) {
    case 0:
        render_data->color.c.code++;
        render_data->color.c.r += (0x80 - render_data->color.c.r) / render_data->color.c.code;
        render_data->color.c.g += (0x80 - render_data->color.c.g) / render_data->color.c.code;
        render_data->color.c.b += (0x80 - render_data->color.c.b) / render_data->color.c.code;
        if (render_data->color.c.code < 8) {
            break;
        }
        render_data->color.word = 0x00808080;
        state->phase = (s16)((u16)state->phase + 1);
        break;

    case 1:
        render_data->color.c.code--;
        if (render_data->color.c.code != 0) {
            break;
        }
        effect = NODE_HEADER(state);
        unlink_node(effect);
        render_data->clut += 0x80;
        render_data->flags &= 0xFFF3;
        register_node(effect, project_sprite_chain);
        state->phase = (s16)((u16)state->phase + 1);
        break;

    case 2:
        if (*state->watch != 0x14) {
            break;
        }
        effect = NODE_HEADER(state);
        unlink_node(effect);
        render_data->clut -= 0x80;
        render_data->flags |= 0xC;
        register_node(effect, &actor_fade_draw_address);
        render_data->color.c.code = 0;
        state->phase = (s16)((u16)state->phase + 1);
        break;

    case 3:
        if (render_data->color.c.code < 8) {
            render_data->color.c.code++;
            render_data->color.c.r = render_data->color.c.g =
                render_data->color.c.b += -render_data->color.c.b / render_data->color.c.code;
        } else {
            NODE_HEADER(state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            retire_tracked_effect_by_id(NODE_HEADER(state));
        }
        break;
    }

    advance_sprite_animation_and_textures(render_data);
}
