#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/item_callbacks_api.h"
#include "dungeon/item/effect.h"

/* Spawns two particles above the source by the actor's height and a small random lift, and after the last count
 * removes the emitter and ends its pending action. */
void tick_paired_particle_emitter(PairedParticleEmitterState *emitter) {
    s32 effect_index;
    OrbitingParticleBody *effect_state;
    ObjectNodeHeader *effect_item;
    SpriteFrameState *sprite;
    ObjectPosition *effect_pos;
    s32 random_values[3];

    random_values[0] = rand();
    random_values[1] = rand();
    random_values[2] = rand();
    for (effect_index = ORBIT_PARTICLE_FLICKER; effect_index >= ORBIT_PARTICLE_STEADY; effect_index--) {
        effect_item = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (effect_item != NULL) {
            effect_item->update_callback = animate_orbiting_effect_particle;
            effect_state = NODE_BODY(effect_item);
            register_node(effect_item, project_sprite_chain);
            effect_state->max_radius = (random_values[0] & 0xF) + 0x10;
            effect_state->angle = random_values[1];
            effect_pos = effect_item->position;
            effect_state->source_x = effect_pos->x.w.i = emitter->origin->x.w.i;
            effect_state->source_y = effect_pos->y.w.i = emitter->origin->y.w.i;
            effect_pos->z.w.i = emitter->origin->z.w.i -
                                entity_height_offsets[emitter->source_actor->creature.species] -
                                (random_values[2] & 0xF);
            effect_state->orbit_center = emitter->origin;
            sprite = effect_item->sprite;
            sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->source = orbiting_particle_sprite_source;
            if (effect_index != ORBIT_PARTICLE_STEADY) {
                sprite->tpage_abr = BLEND_ADD;
            } else {
                sprite->tpage_abr = BLEND_ADD_QUARTER;
            }
            effect_state->ticks_left = 8;
            effect_state->flickering = effect_index;
        }
    }
    emitter->ticks_left--;
    if (emitter->ticks_left <= 0) {
        NODE_MARK_REMOVE(emitter);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
