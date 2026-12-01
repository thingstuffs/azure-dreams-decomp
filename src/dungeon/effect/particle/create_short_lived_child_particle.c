#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"

#ifndef NULL
#define NULL 0
#endif

   /* ((Rec_D_800E3D7C *)arg0)->unk_08.at00_pv.v in create_short_lived_child_particle */

#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "dungeon/data.h"

/* Creates an effect offset from its source with randomized motion. */
void create_short_lived_child_particle(ObjectNodeHeader *source, s16 effect_param, s32 state_value, s16 offset_x, s16 offset_y,
                   s16 offset_z, s32 motion_z)
{
    ColoredLinearParticleBody *effect_state;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(0x211, &source->next);
    if (effect != NULL) {
        effect->update_callback = (void *)tick_colored_linear_effect;
        (effect->position)->x.w.i = (s16)
        ((u16)source->position->x.w.i + offset_x);
        (effect->position)->y.w.i = (s16)
        ((u16)source->position->y.w.i + offset_y);
        (effect->position)->z.w.i = (s16)
        ((u16)source->position->z.w.i + offset_z);
        effect->sprite->depth_bias = 6;
        (effect->position)->velocity_x.v =
        (((rand() & 0x7FFF) - 0x4000) << 4);
        (effect->position)->velocity_y.v =
        (((rand() & 0x7FFF) - 0x4000) << 4);
        effect_state = NODE_BODY(effect);
        (effect->position)->velocity_z.v = motion_z;
        effect_state->unk_14 = effect_param;
        effect_state->ticks_remaining = 8;
        effect_state->total_ticks = 8;
        register_node(effect, child_particle_draw_address);
        effect_state->launch_color.word = state_value;
        effect_state->display_color = state_value;
    }
}
