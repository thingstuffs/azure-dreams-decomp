#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/monster/ghosh_effect_direction_vectors_data.h"

#include "dungeon/data.h"
#include "shared/direction.h"
struct ObjectNodeHeader;

/* Creates an effect with direction-based position offsets and randomized velocity. */
/* Creates a directional Ghosh particle with forward-biased velocity and wide or narrow random spread
 * selected by mode. */
void create_ghosh_spread_particle(ObjectNodeHeader *parent, s16 angle, s32 initial_value, s32 unused, s16 spread_mode)
{
    PackedDirectionOffsets direction_table = ghosh_effect_direction_vectors;
    ObjectNodeHeader *effect;
    GhoshTrailFade *fade;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != 0) {
        effect->update_callback = &func_801718E4;
        effect->position->x.w.i = parent->position->x.w.i;
        effect->position->y.w.i = parent->position->y.w.i;
        effect->position->z.w.i = parent->position->z.w.i - 0x14;
        effect->position->x.w.i += direction_table.pair[FACING_DIRECTION(angle)].x * 0x10;
        effect->position->y.w.i += direction_table.pair[FACING_DIRECTION(angle)].y * 0x10;
        effect->sprite->depth_bias = 6;
        fade = NODE_BODY(effect);
        if (spread_mode == 0) {
            effect->position->velocity_x.v = ((rand() & 0x7FFF) - 0x4000) << 7;
            effect->position->velocity_y.v = ((rand() & 0x7FFF) - 0x4000) << 7;
        }
        else {
            effect->position->velocity_x.v = ((rand() & 0x7FFF) - 0x4000) << 6;
            effect->position->velocity_y.v = ((rand() & 0x7FFF) - 0x4000) << 6;
        }
        effect->position->velocity_z.v = ((rand() & 0x7FFF) - 0x4000) << 5;
        effect->position->velocity_x.v += direction_table.pair[FACING_DIRECTION(angle)].x * 0x160000;
        effect->position->velocity_y.v += direction_table.pair[FACING_DIRECTION(angle)].y * 0x160000;
        fade->spread_angle = angle;
        fade->steps = 7;
        fade->divisor = 7;
        register_node(effect, ghosh_object_callback_2);
        fade->initial_color.word = initial_value;
        fade->color = initial_value;
    }
}
