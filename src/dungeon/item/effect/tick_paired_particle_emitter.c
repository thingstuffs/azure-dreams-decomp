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

/* Spawns two particle effects at the source position, decrements the remaining count and marks the emitter for removal when it reaches zero. */
void tick_paired_particle_emitter(PairedParticleEmitterState *emitter) {
    s32 effect_index;
    OrbitingParticleBody *effect_state;
    ObjectNodeHeader *effect_item;
    SpriteFrameState *effect_block;
    ObjectPosition *effect_pos;
    s32 random_values[3];

    random_values[0] = rand();
    random_values[1] = rand();
    random_values[2] = rand();
    for (effect_index = 1; effect_index >= 0; effect_index--) {
        effect_item = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (effect_item != 0) {
            effect_item->update_callback = animate_orbiting_effect_particle;
            effect_state = NODE_BODY(effect_item);
            register_node(effect_item, project_sprite_chain);
            effect_state->max = (random_values[0] & 0xF) + 0x10;
            effect_state->angle = random_values[1];
            effect_pos = effect_item->position;
            effect_state->source_x = effect_pos->x.w.i = emitter->data->x.w.i;
            effect_state->source_y = effect_pos->y.w.i = emitter->data->y.w.i;
            effect_pos->z.w.i = emitter->data->z.w.i - entity_height_offsets[emitter->meta->species]
                - (random_values[2] & 0xF);
            effect_state->work = emitter->data;
            effect_block = effect_item->sprite;
            effect_block->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_block->source = orbiting_particle_sprite_source;
            if (effect_index != 0) {
                effect_block->tpage_abr = BLEND_ADD;
            } else {
                effect_block->tpage_abr = BLEND_ADD_QUARTER;
            }
            effect_state->count = 8;
            effect_state->mode = effect_index;
        }
    }
    emitter->count--;
    if (emitter->count <= 0) {
        NODE_MARK_REMOVE(emitter);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
