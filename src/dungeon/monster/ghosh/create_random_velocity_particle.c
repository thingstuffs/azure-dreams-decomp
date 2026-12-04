#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/ghosh/growing_particle.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "slus.h"
#include "dungeon/monster/ghosh.h"


void update_accelerating_growing_particle(GhoshGrowingParticleBody *effect_arg, ObjectPosition *position, SpriteFrameState *animation);

/* Creates a visual effect at an offset position with randomized state. */
/* Creates an offset dark-gray Ghosh particle with randomized velocity, scale 0x400, and the
 * growing-particle callback. */
void create_random_velocity_particle(ObjectPosition *position, s32 x_offset, s32 y_offset, s32 z_offset)
{
    ObjectNodeHeader *object;
    ObjectPosition *transform;
    SpriteFrameState *display;
    GhoshGrowingParticleBody *state;
    s32 random_value;
    s32 z_fixed;
    u16 x_integer;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        state = NODE_BODY(object);
        state->remaining_ticks = 0x1A;
        object->update_callback = update_accelerating_growing_particle;
        register_node(object, project_sprite_chain);

        display = object->sprite;
        display->tpage_abr = 0x40;
        display->depth_bias = 6;
        display->flags |= 0xC;

        transform = object->position;
        transform->x.v = position->x.v;
        transform->y.v = position->y.v;

        x_integer = ((u16)(transform->x.w.i));
        z_fixed = position->z.v;
        transform->x.w.i = x_integer + x_offset;
        transform->z.v = z_fixed;
        (transform->y).w.i += (y_offset);
        (transform->z).w.i += (z_offset);

        random_value = rand();
        state->velocity_x = random_value - 0x8000;
        random_value = rand();
        state->velocity_y = random_value - 0x8000;
        random_value = rand();
        state->velocity_z = random_value - 0x40000;

        display = object->sprite;
        display->scale_y = 0x400;
        display->scale_x = 0x400;
        display->color.c.b = 0x16;
        display->color.c.g = 0x16;
        display->color.c.r = 0x16;
        display->clut = 0x7DCF;
        display->flags |= 0x100;
        select_record_entry_and_value(display, effect_sprite_sources, 0);
    }
}
