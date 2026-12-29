#include "common.h"
#include "engine/node/registration.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle/converging_fade.h"

#include "engine/node/allocation.h"

/* Start a fading particle 40 units above the offset position and accelerate it back along the supplied offsets. */
void create_converging_fading_particle(
    ObjectNodeHeader *source, s32 color, s32 fade_level, s32 offset_x,
    s32 offset_y, s32 offset_z)
{
    ObjectNodeHeader *object;
    ConvergingFadeBody *body;
    s32 velocity_term;
    s32 quotient_x;
    s32 quotient_y;
    s32 quotient_z;
    s32 velocity_z_acceleration_or_color;

    object = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (object != 0) {
        object->update_callback = update_converging_fading_particle;

        object->position->x.w.i =
            source->position->x.w.i + offset_x;
        object->position->y.w.i =
            source->position->y.w.i + offset_y;
        object->position->z.w.i =
            source->position->z.w.i + offset_z - 40;

        body = NODE_BODY(object);
        body->target_x = source->position->x.w.i;
        body->target_y = source->position->y.w.i;
        body->target_z = source->position->z.w.i;

        quotient_x = -(offset_x << 16) / ((s16)fade_level / 8);
        velocity_term = quotient_x / 2;
        body->velocity_x = velocity_term;
        velocity_term = -(offset_y << 16);
        quotient_y = velocity_term / ((s16)fade_level / 8);
        velocity_term = quotient_y / 2;
        body->velocity_y = velocity_term;
        velocity_term = -(offset_z << 16);
        quotient_z = velocity_term / ((s16)fade_level / 8);
        velocity_z_acceleration_or_color = quotient_z / 2;
        body->velocity_z = velocity_z_acceleration_or_color;

        velocity_z_acceleration_or_color = quotient_x;
        if (velocity_z_acceleration_or_color < 0) {
            velocity_z_acceleration_or_color += 3;
        }
        body->acceleration_x = velocity_z_acceleration_or_color >> 2;

        body->acceleration_y = quotient_y / 4;

        body->acceleration_z = quotient_z / 4;

        body->fade_level = fade_level;
        register_node(object, child_particle_draw_address);
        velocity_z_acceleration_or_color = color;
        body->base_color.word = velocity_z_acceleration_or_color;
        body->draw_color = color;
    }

}
