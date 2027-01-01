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
#include "engine/node/registration.h"

/* Spawn an offset effect with each horizontal velocity component reversed and independently doubled or tripled.
 * Give it zero or half a unit of downward speed. */
void spawn_person_offset_effect(ObjectPosition *radial_source, s16 angle) {
    s16 *y_step;
    s16 *x_steps;
    u32 direction;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    PersonOffsetEffectBody *effect_state;
    ObjectNodeHeader *effect;

    angle >>= DIRECTION_SHIFT;
    direction = angle & DIRECTION_MASK;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        motion = effect->position;
        sprite = effect->sprite;
        effect_state = NODE_BODY(effect);
        effect->update_callback = update_person_effect_fade;
        register_node(effect, project_sprite_chain);
        x_steps = dir_step_x;
        y_step = &dir_step_y[direction];
        motion->x.w.i =
            (radial_source->x.w.i -
             (x_steps[direction] * 16));
        motion->y.w.i =
            (radial_source->y.w.i - (*y_step * 16));
        motion->z.w.i = radial_source->z.w.i;
        motion->velocity_x.v =
            0 - (radial_source->velocity_x.v *
                 ((rand() & 1) + 2));
        motion->velocity_y.v =
            0 - (radial_source->velocity_y.v *
                 ((rand() & 1) + 2));
        motion->velocity_z.v = (~rand() & 1) << 15;
        select_record_entry_and_value(sprite, &radial_sprite_entries, 0);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_state->ticks_left = (rand() & 3) | 4;
    }
}
