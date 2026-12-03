#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "sdk/libc.h"
#include "town/person/effects.h"
#include "town/person/offset_effect_body.h"
#include "slus.h"
#include "town/person.h"
#include "town/data.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */



/* Spawns an offset effect with randomized motion opposite the source velocity. */
void spawn_person_offset_effect(PersonRadialEffectSource *source, u32 angle)
{
    s16 *y_step;
    s16 *x_steps;
    u32 direction;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    PersonOffsetEffectBody *effect_state;
    ObjectNodeHeader *effect;

    angle >>= 9;
    direction = angle & 7;
    effect = allocate_flagged_object_node(0x212);
    if (effect != NULL) {
        motion = effect->position;
        sprite = effect->sprite;
        effect_state = NODE_BODY(effect);
        effect->update_callback = update_person_effect_fade;
        register_node(effect, project_sprite_chain);
        x_steps = dir_step_x;
        y_step = &dir_step_y[direction];
        motion->x.w.i =
            (s16)(source->x -
                  (x_steps[direction] * 0x10));
        motion->y.w.i =
            (s16)(source->y - (*y_step * 0x10));
        motion->z.w.i = source->z;
        motion->velocity_x.v =
            0 - (source->velocity_x *
                 ((rand() & 1) + 2));
        motion->velocity_y.v =
            0 - (source->velocity_y *
                 ((rand() & 1) + 2));
        motion->velocity_z.v = (~rand() & 1) << 0xF;
        select_record_entry_and_value(sprite, &radial_sprite_entries, 0);
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->tpage_abr = 0x60;
        sprite->flags |= 0xC;
        effect_state->ticks_left = (rand() & 3) | 4;
    }
}
