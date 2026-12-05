#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/monster/ghosh_effect_direction_vectors_data.h"

#include "dungeon/data.h"
struct ObjectNodeHeader;
extern void func_801718E4(u8 *effect, s32 *motion);

/* Creates an effect with direction-based position offsets and randomized velocity. */
/* Creates a directional Ghosh particle with forward-biased velocity and wide or narrow random spread
 * selected by mode. */
void create_ghosh_spread_particle(ObjectNodeHeader *source, s16 angle, s32 initial_value, s32 unused, s16 spread_mode)
{
    u16 saved_angle = angle;
    GhoshEffectDirectionTable direction_table = ghosh_effect_direction_vectors;
    ObjectPosition *y_position;
    ObjectPosition *x_position;
    ObjectPosition *motion;
    GhoshEffectDirectionPair *direction_entry;
    ObjectPosition *y_motion;
    ObjectNodeHeader *effect;
    void *effect_obj;
    GhoshTrailFade *fade;
    s32 motion_value;
    s32 y_velocity;
    ObjectPosition *velocity_base;
    GhoshEffectDirectionPair *entry;

    effect = allocate_list_node(0x211, &source->next);
    if (effect != 0) {
        effect->update_callback = &func_801718E4;
        entry = (GhoshEffectDirectionPair *)((u8 *)&direction_table + ((angle >> 7) & 0x1C));
        effect->position->x.w.i = *(u16 *)&source->position->x.w.i;
        effect->position->y.w.i = *(u16 *)&source->position->y.w.i;
        effect->position->z.w.i = (s16) (*(u16 *)&source->position->z.w.i - 0x14);
        x_position = effect->position;
        x_position->x.w.i = (u16) (x_position->x.w.i + entry->x * 0x10);
        y_position = effect->position;
        y_position->y.w.i = (u16) (y_position->y.w.i
            + (((s32) (entry->y << 0x10)) >> 0xC));
        effect->sprite->depth_bias = 6;
        fade = NODE_BODY(effect);
        if (spread_mode == 0) {
            effect->position->velocity_x.v =
                (((rand() & 0x7FFF) - 0x4000) << 7);
            y_velocity = (s32) (((rand() & 0x7FFF) - 0x4000) << 7);
            velocity_base = effect->position;
            velocity_base->velocity_y.v = y_velocity;
        }
        else {
            effect->position->velocity_x.v =
                (((rand() & 0x7FFF) - 0x4000) << 6);
            y_velocity = (s32) (((rand() & 0x7FFF) - 0x4000) << 6);
            velocity_base = effect->position;
            velocity_base->velocity_y.v = y_velocity;
        }
        motion_value = (s32) (((rand() & 0x7FFF) - 0x4000) << 5);
        direction_entry = (GhoshEffectDirectionPair *)((u8 *)&direction_table + ((saved_angle >> 7) & 0x1C));
        motion = (ObjectPosition *)(effect_obj = effect->position);
        motion->velocity_z.v = motion_value;
        effect_obj = effect;

        motion = ((ObjectNodeHeader *)effect_obj)->position;
        motion->velocity_x.v = (s32) (motion->velocity_x.v + direction_entry->x * 0x160000);
        y_motion = ((ObjectNodeHeader *)effect_obj)->position;
        y_motion->velocity_y.v = (s32) (y_motion->velocity_y.v + ((s16) direction_entry->y) * 0x160000);
        *((u16 *) (((s8 *) fade) + 0x14)) = saved_angle;
        fade->steps = 7;
        fade->divisor = 7;
        register_node(effect_obj, ghosh_object_callback_2);
        fade->initial_color.word = initial_value;
        fade->color = initial_value;
    }
}
