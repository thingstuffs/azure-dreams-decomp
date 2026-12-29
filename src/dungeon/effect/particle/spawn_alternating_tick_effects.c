#include "dungeon/effect/particle.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"


void D_8010CEE0(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawn a 30-tick effect on odd ages 1 through 21 and remove the emitter when its lifetime ends. */
void spawn_alternating_tick_effects(TimedParticleEmitter *effect, ObjectPosition *origin, SpriteFrameState *sprite) {
    EmitterParticleNode *spawned_effect;
    SpriteFrameState *particle_sprite;
    ObjectPosition *position;

    if (++effect->age < 23 && (effect->age & 1)) {
        spawned_effect = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (spawned_effect != NULL) {
            func_7010D230(spawned_effect, effect, origin, sprite);
            spawned_effect->body.remaining_ticks = 0x1E;
            spawned_effect->body.initial_ticks = 0x1E;
            spawned_effect->header.update_callback = D_8010CEE0;

            position = spawned_effect->header.position;
            position->z.w.i -= emitter_height_offsets[effect->source->creature.species] >> 1;

            particle_sprite = spawned_effect->header.sprite;
            spawned_effect->body.command = alternating_tick_effect_sprite_command;
            particle_sprite->source = &spawned_effect->body.command;
            particle_sprite->tpage_abr = BLEND_SUBTRACT;
            particle_sprite->scale_x = particle_sprite->scale_y = 0x32C8;
            particle_sprite->depth_bias = 0x64;
            particle_sprite->color.word = 0;
        }
    }

    if (--effect->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(effect)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
