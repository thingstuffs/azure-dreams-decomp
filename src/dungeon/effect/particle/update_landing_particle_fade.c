#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"


/* Updates object motion, landing, and fading before marking it finished. */
void update_landing_particle_fade(ScatterLandingSparksOnGridBody *object, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 height;
    u32 state;
    s32 counter_check;
    s32 next_tick;

    state = object->phase;
    switch (state) {
    case 0:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;

        height = motion->z.w.i;
        motion->velocity_z.v += object->gravity;
        if (((s16)sample_terrain_surface_height((u16)motion->x.w.i,
                           (u16)motion->y.w.i, (s16)(motion->z.w.i - 4)) - 15) < height) {
            object->unk_54 = 0;
            motion->z.w.i =
                (s16)sample_terrain_surface_height((u16)motion->x.w.i,
                              (u16)motion->y.w.i, (s16)(motion->z.w.i - 4)) - 2;
            motion->z.w.frac = 0;
            object->ticks = 0;
            object->phase++;
        }
        counter_check = object->ticks;
        next_tick = counter_check + 1;
        counter_check = (s16)counter_check < 60;
        object->ticks = next_tick;
        if (counter_check) {
            return;
        }

        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;

    case 1:
    {
        s32 source_size = sprite->scale_y;
        next_tick = source_size << 1;
        next_tick += source_size;
        sprite->scale_y = next_tick;
        sprite->scale_x = next_tick;
        object->ticks = 0;
        object->phase++;
        return;
    }

    case 2:
        if (encounter_blink_update_flag == 0) {
            return;
        }
        object->ticks = 0;
        object->phase++;
        return;

    case 3:
        if ((s16)object->ticks++ < 20) {
            return;
        }
        sprite->tpage_abr = 0;
        sprite->flags |= 0xC;

        object->ticks = 0;
        object->phase++;
        return;

    case 4:
        sprite->color.c.r =
            ((10 - (s16)object->ticks) * 255) / 10;
        sprite->color.c.g = sprite->color.c.b =
            ((10 - (s16)object->ticks) * 32) / 10;
        counter_check = object->ticks;
        next_tick = counter_check + 1;
        counter_check = (s16)counter_check < 10;
        object->ticks = next_tick;
        if (counter_check) {
            return;
        }

        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    default:
        return;
    }
}
