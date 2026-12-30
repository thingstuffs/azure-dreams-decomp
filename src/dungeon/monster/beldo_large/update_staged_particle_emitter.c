#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "dungeon/effect/particle.h"
#include "shared/audio_commands.h"

enum {
    BELDO_EMITTER_INIT = 0,
    BELDO_EMITTER_BURST = 1,
    BELDO_EMITTER_SCATTER = 2,
    BELDO_EMITTER_WAIT_REMOVE = 3,
    BELDO_EMITTER_ALT_WAIT_REMOVE = 4
};

/* Emits particles and sounds in two timed phases, then waits a few frames and removes itself. */
void update_staged_particle_emitter(PlayerCenteredSequenceEffectBody *effect) {
    s32 particle_index;

    switch (effect->phase) {
    case BELDO_EMITTER_INIT:
        effect->phase += 1;
        effect->launch_velocity = 0xFFE80000;

    /* fallthrough */
    case BELDO_EMITTER_BURST: {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        for (particle_index = 0; particle_index < 3; particle_index++) {
            create_short_lived_child_particle(NODE_HEADER(effect), 0, 0x2040F0, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                              (rand() & 0xF) - 0x40,
                                              effect->launch_velocity);
        }

        for (particle_index = 0; particle_index < 5; particle_index++) {
            create_short_lived_colored_particle(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8,
                                                (rand() & 0xF) - 8, (rand() & 0xF) - 0x40, effect->launch_velocity);
        }

        for (particle_index = 0; particle_index < 4; particle_index++) {
            create_short_lived_red_spark(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                         (rand() & 0xF) - 0x40,
                                         effect->launch_velocity);
        }

        effect->launch_velocity += 0xA000;
        create_ballistic_landing_particle(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                          (rand() & 0xF) - 0x40,
                                          effect->launch_velocity);

        if ((effect->frame & 7) == 0) {
            play_sound_if_enabled(AUDIO_BELDO_RIBBON_SPARKS);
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

    case BELDO_EMITTER_SCATTER: {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        for (particle_index = 0; particle_index < 2; particle_index++) {
            create_short_lived_colored_particle(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8,
                                                (rand() & 0xF) - 8, (rand() & 0xF) - 0x40, effect->launch_velocity);
        }
        for (particle_index = 0; particle_index < 2; particle_index++) {
            create_short_lived_red_spark(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                         (rand() & 0xF) - 0x40,
                                         effect->launch_velocity);
        }
        effect->launch_velocity += 0x2000;
        if (effect->frame >= 0xF && effect->frame <= 0x19) {
            scatter_landing_sparks_on_grid(NODE_HEADER(effect));
        }
        if (effect->frame == 0xF ||
            effect->frame == 0x14 ||
            effect->frame == 0x19) {
            create_jittered_landing_spark(NODE_HEADER(effect));
        }
        if (effect->frame < 0x1F &&
            (effect->frame & 1) == 0) {
            create_ballistic_landing_particle(NODE_HEADER(effect), 0, 0x2020F0, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                              (rand() & 0xF) - 0x40,
                                              effect->launch_velocity);
        }
        if ((effect->frame & 7) == 0) {
            play_sound_if_enabled(AUDIO_BELDO_RIBBON_SPARKS);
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

    case BELDO_EMITTER_WAIT_REMOVE:
    case BELDO_EMITTER_ALT_WAIT_REMOVE: {
        u16 frame;
        s32 next_frame;
        s32 within_duration;

        frame = effect->frame;
        next_frame = frame + 1;
        within_duration = (s16)frame < 0xA;
        effect->frame = next_frame;
        if (!within_duration) {
            NODE_MARK_REMOVE(effect);
        }
        return;
    }
    default:
        return;
    }
}
