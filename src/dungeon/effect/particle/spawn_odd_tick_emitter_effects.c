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
    ObjectPosition *position;
    EmitterParticleNode *effect;
    SpriteFrameState *particle_sprite;

    if (++emitter->age < 23 && (emitter->age & 1)) {
        effect = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            func_7010C274(effect, emitter, origin, sprite);
            effect->body.remaining_ticks = 30;
            effect->body.initial_ticks = 30;
            effect->header.update_callback = update_growing_spinning_particle;
            position = effect->header.position;
            position->z.w.i -= emitter_height_offsets[emitter->source->creature.species] >> 1;
            particle_sprite = effect->header.sprite;
            effect->body.command = odd_tick_emitter_sprite_command;
            particle_sprite->source = &effect->body.command;
            particle_sprite->scale_x = particle_sprite->scale_y = 0x3E8;
            particle_sprite->depth_bias = 100;
        }
    }
    if (--emitter->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
