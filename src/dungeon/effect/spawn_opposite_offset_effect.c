#include "shared/object_node.h"
#include "dungeon/effect/state.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "sdk/libc.h"
#include "slus.h"
#include "dungeon/effect.h"
#include "engine/node/registration.h"




/* Spawns a sprite behind the source with its X and Y velocities reversed and enlarged, and a random Z velocity. */
void spawn_opposite_offset_effect(ObjectPosition *source, u32 direction_bits) {
    s16 *y_offset;
    s16 *x_offsets;
    u32 direction;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    OppositeOffsetEffectBody *effect_params;
    ObjectNodeHeader *effect;

    direction_bits >>= DIRECTION_SHIFT;
    direction = direction_bits & DIRECTION_MASK;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        motion = effect->position;
        sprite = effect->sprite;
        effect_params = NODE_BODY(effect);
        effect->update_callback = update_accelerating_fading_sprite;
        register_node(effect, project_sprite_chain);
        x_offsets = dir_step_x;
        y_offset = &dir_step_y[direction];
        motion->x.w.i =
            (source->x.w.i -
                  (x_offsets[direction] * 0x10));
        motion->y.w.i =
            (source->y.w.i - (*y_offset * 0x10));
        motion->z.w.i = source->z.w.i;
        motion->velocity_x.v =
            0 - (source->velocity_x.v * ((rand() & 1) + 2));
        motion->velocity_y.v =
            0 - (source->velocity_y.v * ((rand() & 1) + 2));
        motion->velocity_z.v = (~rand() & 1) << 0xF;
        select_record_entry_and_value(sprite, &secondary_sprite, 0);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_params->red_step = effect_params->green_step = effect_params->blue_step = 0x10;
        effect_params->lifetime = (rand() & 3) | 4;
        effect_params->acceleration_z = 0x800;
    }
}
