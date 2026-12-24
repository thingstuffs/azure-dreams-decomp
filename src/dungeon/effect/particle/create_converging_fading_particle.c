#include "common.h"
#include "engine/node/registration.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle/converging_fade.h"

extern ObjectNodeHeader *allocate_list_node(s32, void *);

/* Creates an offset object and initializes its source position and motion parameters. */
void create_converging_fading_particle(
    ObjectNodeHeader *source, s32 initial_value, s32 duration, s32 offset_x,
    s32 offset_y, s32 offset_z)
{
    ObjectNodeHeader *object;
    ConvergingFadeBody *state;
    s32 calculation;
    s32 quotient_x;
    s32 quotient_y;
    s32 quotient_z;
    s32 rounded_x;

    object = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, source);
    if (object != 0) {
        object->update_callback = update_converging_fading_particle;

        object->position->x.w.i =
            source->position->x.w.i + offset_x;
        object->position->y.w.i =
            source->position->y.w.i + offset_y;
        object->position->z.w.i =
            source->position->z.w.i + offset_z - 40;

        state = NODE_BODY(object);
        state->target_x = source->position->x.w.i;
        state->target_y = source->position->y.w.i;
        state->target_z = source->position->z.w.i;

        quotient_x = -(offset_x << 16) / ((s16)duration / 8);
        calculation = quotient_x / 2;
        state->velocity_x = calculation;
        calculation = -(offset_y << 16);
        quotient_y = calculation / ((s16)duration / 8);
        calculation = quotient_y / 2;
        state->velocity_y = calculation;
        calculation = -(offset_z << 16);
        quotient_z = calculation / ((s16)duration / 8);
        rounded_x = quotient_z / 2;
        state->velocity_z = rounded_x;

        rounded_x = quotient_x;
        if (rounded_x < 0) {
            rounded_x += 3;
        }
        state->acceleration_x = rounded_x >> 2;

        state->acceleration_y = quotient_y / 4;

        state->acceleration_z = quotient_z / 4;

        state->fade_level = duration;
        register_node(object, child_particle_draw_address);
        rounded_x = initial_value;
        state->base_color.word = rounded_x;
        state->draw_color = initial_value;
    }

}
