#include "common.h"
#include "engine/node/registration.h"
#include "dungeon/effect/mesh.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/data.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/baloon.h"

#ifndef NULL
#define NULL 0
#endif

/* The installed decay callback scales the source RGB bytes by the remaining life. */
typedef struct EffectBase {
    s32 source_color;
    u8 pad_04[4];
    s32 displayed_color;
    u8 pad_0C[8];
    u16 angle;
    u8 pad_16[0x1C];
    s16 life;
    s16 initial_life;
} EffectBase;

/* Spawns an effect offset from the source with randomized velocity biased along the given angle. */
void spawn_angled_random_velocity_effect(ObjectNodeHeader *source, u32 angle, s32 effect_param) {
    ObjectPosition *position_x;
    ObjectPosition *position_y;
    ObjectPosition *velocity_x;
    ObjectPosition *velocity_y;
    ActorDirectionStep *direction;
    EffectBase *base;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(0x211, &source->next);
    if (effect != NULL) {
        base = NODE_BODY(effect);
        effect->update_callback = &D_800D707C;
        effect->position->x.w.i = source->position->x.w.i;
        effect->position->y.w.i = source->position->y.w.i;
        effect->position->z.w.i = source->position->z.w.i - 0x58;
        direction = &actor_direction_step_pairs[(angle >> 9) & 7];
        position_x = effect->position;
        position_x->x.w.i = (u16)
        ((u16)position_x->x.w.i +
            (direction->x * 0x12));
        position_y = effect->position;
        position_y->y.w.i = (u16)
        ((u16)position_y->y.w.i +
            (direction->y * 0x12));
        effect->position->velocity_x.v =
        (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_y.v =
        (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_z.v =
        (((rand() & 0x7FFF) - 0x4000) * 0x10);
        velocity_x = effect->position;
        velocity_x->velocity_x.v =
        (velocity_x->velocity_x.v +
            (direction->x * 0x1C0000));
        {
            s32 direction_y = direction->y;

            velocity_y = effect->position;
            velocity_y->velocity_y.v =
            (velocity_y->velocity_y.v +
                (direction_y * 0x1C0000));
            base->angle = angle;
            base->life = 0xC;
            base->initial_life = 0xC;
            register_node(effect, queue_projected_mesh_points_and_texture_packets);
            base->source_color = effect_param;
            base->displayed_color = effect_param;
        }
    }
}
