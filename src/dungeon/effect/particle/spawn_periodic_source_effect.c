#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "sdk/memory.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


void D_8010C460(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawn an effect on odd ages below 23 and retire the emitter when its countdown ends. */
void spawn_periodic_source_effect(TimedParticleEmitter *emitter, ObjectPosition *origin, SpriteFrameState *sprite) {
    ObjectPosition *effect_position;
    EmitterParticleNode *effect;
    SpriteFrameState *render_state;

    if (++emitter->age < 23 && (emitter->age & 1)) {
        effect = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            func_7010C7A8(effect, emitter, origin, sprite);
            effect->body.remaining_ticks = 0x1E;
            effect->body.initial_ticks = 0x1E;
            effect->header.update_callback = D_8010C460;
            effect_position = effect->header.position;
            effect_position->z.w.i -= emitter_height_offsets[emitter->source->creature.species] >> 1;
            render_state = effect->header.sprite;
            effect->body.command = periodic_source_effect_sprite_command;
            render_state->source = &effect->body.command;
            render_state->scale_x = render_state->scale_y = 0x32C8;
            render_state->depth_bias = 0x64;
            render_state->color.word = 0;
        }
    }
    if (--emitter->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
