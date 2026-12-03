#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "dungeon/data.h"


   /* dst in create_random_spin_effect */


/* Allocate and initialize a randomized object from the source and initial data. */
s32 create_random_spin_effect(FacingTravelSpell *source, ObjectPosition *init_data)
{
    ObjectNodeHeader *object;
    ColorCyclingShrinkEffect *payload;
    SpriteFrameState *part;
    s32 variant_random;
    s32 random_value;
    s32 scale;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        payload = NODE_BODY(object);
        object->update_callback = D_80024F4C;
        payload->owner = source;
        payload->phase = 0;
        payload->elapsed_ticks = 0;

        variant_random = rand();
        payload->color_step = variant_random % 7;
        payload->duration = source->duration;

        random_value = rand();
        payload->orbit_angle = random_value % 0x1000;
        payload->target = source->target;

        part = object->sprite;
        part->color.c.b = 0x80;
        part->color.c.g = 0x80;
        part->color.c.r = 0x80;
        part->clut = 0x7E01;
        part->source = tinted_sprite_entries;
        part->flags = part->flags | 0xC;
        part->tpage_abr = part->tpage_abr | 0x20;
        part->flags = part->flags | 0x100;

        random_value = rand();
        {
            void *setup_object = object;

            part->angle_z = random_value % 0x1000;
            scale = 0x400;
            part->scale_y = scale;
            part->scale_x = scale;
            register_node(setup_object, project_sprite_chain);
        }

        {
            ObjectPosition *object_data;
            {
                object_data = object->position;
                *object_data = *init_data;
                return (s32)object;
            }
        }
    }
    {
        s32 failure_result = 0;
        return failure_result;
    }
}
