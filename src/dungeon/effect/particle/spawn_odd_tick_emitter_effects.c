#include "common.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


/* Spawn effects on early odd ticks and retire the emitter when its timer expires. */
void spawn_odd_tick_emitter_effects(TimedParticleEmitter *emitter, ObjectPosition *origin, SpriteFrameState *sprite) {
    ObjectPosition *effect_state;
    EmitterParticleNode *effect;
    SpriteFrameState *effect_config;

    if (++emitter->age < 23 && (emitter->age & 1)) {
        effect = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            func_7010C274(effect, emitter, origin, sprite);
            effect->body.remaining_ticks = 0x1E;
            effect->body.initial_ticks = 0x1E;
            effect->header.update_callback = D_8010BF40;
            effect_state = effect->header.position;
            effect_state->z.w.i -= emitter_height_offsets[emitter->source->creature.species] >> 1;
            effect_config = effect->header.sprite;
            effect->body.command = odd_tick_emitter_sprite_command;
            effect_config->source = &effect->body.command;
            effect_config->scale_x = effect_config->scale_y = 0x3E8;
            effect_config->depth_bias = 0x64;
        }
    }
    if (--emitter->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
