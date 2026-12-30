#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"

/* ScatterLandingSparksOnGridBody.phase controls motion, landing and removal. */
enum LandingSparkPhase {
    LANDING_SPARK_FLY = 0, /* Move under gravity until the spark lands or times out */
    LANDING_SPARK_EXPAND = 1, /* Triple both sprite scales on landing */
    LANDING_SPARK_WAIT_BLINK = 2, /* Wait for the encounter blink update before starting the delay */
    LANDING_SPARK_DELAY_BLEND = 3, /* Wait twenty ticks before enabling semitransparency */
    LANDING_SPARK_FADE = 4, /* Fade all channels to black and remove the spark */
};

/* Flies a spark until it lands, then enlarges it, waits for encounter_blink_update_flag and fades it out; one that
 * stays in the air is removed. */
void update_landing_particle_fade(ScatterLandingSparksOnGridBody *body, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    s32 height;
    s32 counter_check;
    s32 next_tick;
    s32 scale;

    switch (body->phase) {
    case LANDING_SPARK_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;

        height = position->z.w.i;
        position->velocity_z.v += body->gravity;
        if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 15) < height) {
            body->unk_54 = 0;
            position->z.w.i =
                sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 2;
            position->z.w.frac = 0;
            body->ticks = 0;
            body->phase++;
        }
        counter_check = body->ticks;
        next_tick = counter_check + 1;
        counter_check = (s16)counter_check < 60;
        body->ticks = next_tick;
        if (counter_check) {
            return;
        }

        NODE_MARK_REMOVE(body);
        return;

    case LANDING_SPARK_EXPAND: {
        s32 source_size = sprite->scale_y;
        scale = source_size << 1;
        scale += source_size;
        sprite->scale_x = sprite->scale_y = scale;
        body->ticks = 0;
        body->phase++;
        return;
    }

    case LANDING_SPARK_WAIT_BLINK:
        if (encounter_blink_update_flag == 0) {
            return;
        }
        body->ticks = 0;
        body->phase++;
        return;

    case LANDING_SPARK_DELAY_BLEND:
        if ((s16)body->ticks++ < 20) {
            return;
        }
        sprite->tpage_abr = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        body->ticks = 0;
        body->phase++;
        return;

    case LANDING_SPARK_FADE:
        sprite->color.c.r =
            ((10 - (s16)body->ticks) * LANDING_SPARK_RED) / 10;
        sprite->color.c.g = sprite->color.c.b =
            ((10 - (s16)body->ticks) * LANDING_SPARK_GREEN_BLUE) / 10;
        counter_check = body->ticks;
        next_tick = counter_check + 1;
        counter_check = (s16)counter_check < 10;
        body->ticks = next_tick;
        if (counter_check) {
            return;
        }

        NODE_MARK_REMOVE(body);

        return;
    default:
        return;
    }
}
