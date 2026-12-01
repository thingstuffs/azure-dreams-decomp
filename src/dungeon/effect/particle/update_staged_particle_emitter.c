#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/effect/particle/landing_sparks.h"

extern void create_short_lived_child_particle(void *, s32, s32, s32, s32, s32, s32); /* Unprototyped: the wide local parameters preserve this call; canonical s16 parameters change its bytes */
extern void create_short_lived_colored_particle(void *, s32, s32, s32, s32, s32, s32);
extern void create_ballistic_landing_particle(void *, s32, s32, s32, s32, s32, s32);
extern void scatter_landing_sparks_on_grid(struct ObjectNodeHeader *source); /* owner include/dungeon/effect/particle.h: not included here because its create_short_lived_child_particle prototype changes this file's bytes */
extern void create_short_lived_red_spark(void *, s32, s32, s32, s32, s32, s32);

/* Advances a timed particle effect, emitting particles and sounds until completion. */
void update_staged_particle_emitter(PlayerCenteredSequenceEffectBody *effect)
{
    s32 particle_index;
    s32 state;

    state = effect->phase;
    switch (state) {
    case 0:
        effect->phase += 1;
        effect->launch_velocity = (s32)0xFFE80000;

    case 1:
    {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        for (particle_index = 0; particle_index < 3; particle_index++) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_short_lived_child_particle(NODE_HEADER(effect), 0, 0x2040F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }

        for (particle_index = 0; particle_index < 5; particle_index++) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_short_lived_colored_particle(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }

        for (particle_index = 0; particle_index < 4; particle_index++) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_short_lived_red_spark(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }

        effect->launch_velocity += 0xA000;
        {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_ballistic_landing_particle(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          ~((~(rand() & 0xF)) & 0x3F),
                          effect->launch_velocity);
        }

        if ((effect->frame & 7) == 0) {
            play_sound_if_enabled(0x81D);
        }
        frame = effect->frame;
        next_frame = frame + 1;
        within_duration = (s16)frame < 0x14;
        effect->frame = next_frame;
        if (within_duration) {
            return;
        }
        effect->frame = 0;
        effect->phase += 1;
        return;
    }

    case 2:
    {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        for (particle_index = 0; particle_index < 2; particle_index++) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_short_lived_colored_particle(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }
        for (particle_index = 0; particle_index < 2; particle_index++) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_short_lived_red_spark(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }
        effect->launch_velocity += 0x2000;
        if ((u16)(effect->frame - 0xF) < 0xB) {
            scatter_landing_sparks_on_grid(NODE_HEADER(effect));
        }
        if (effect->frame == 0xF ||
            effect->frame == 0x14 ||
            effect->frame == 0x19) {
            create_jittered_landing_spark(NODE_HEADER(effect));
        }
        if (effect->frame < 0x1F &&
            (effect->frame & 1) == 0) {
            s32 jitter_x;
            s32 jitter_y;
            jitter_x = (s16)((rand() & 0xF) - 8);
            jitter_y = (s16)((rand() & 0xF) - 8);
            create_ballistic_landing_particle(NODE_HEADER(effect), 0, 0x2020F0, jitter_x, jitter_y,
                          (rand() & 0xF) | -0x40,
                          effect->launch_velocity);
        }
        if ((effect->frame & 7) == 0) {
            play_sound_if_enabled(0x81D);
        }
        frame = effect->frame;
        next_frame = frame + 1;
        within_duration = (s16)frame < 0x28;
        effect->frame = next_frame;
        if (within_duration) {
            return;
        }
        effect->frame = 0;
        effect->phase += 1;
        return;
    }

    case 3:
    case 4:
    {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        frame = effect->frame;
        next_frame = frame + 1;
        within_duration = (s16)frame < 0xA;
        effect->frame = next_frame;
        if (!within_duration) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        return;
    }
    default:
        return;
    }
}
