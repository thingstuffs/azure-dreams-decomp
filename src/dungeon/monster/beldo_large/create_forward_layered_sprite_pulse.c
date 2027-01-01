#include "shared/object_node.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"

#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "slus.h"

#include "dungeon/effect/sprite/beldo_pulse_data.h"
#include "shared/direction.h"

/* Creates sixteen flickering pulses of growing size at one spot in front of Beldo, above the floor. */
void create_forward_layered_sprite_pulse(s32 unused_phase, ActorRecord *unused_target_state) {
    PackedDirectionOffsets direction_offsets;
    s32 effect_index;
    SpriteFrameState *layer_sprite;
    ObjectPosition *effect_pos;
    SpriteFrameState *sprite;
    ObjectPosition *source_pos;
    ActorRecord *source_state;
    ObjectNodeHeader *effect;
    LayeredSpritePulseBody *effect_state;

    direction_offsets = beldo_direction_steps;
    source_state = NODE_BODY(beldo_actor_node);
    source_pos = beldo_actor_node->position;
    for (effect_index = 0; effect_index < SPRITE_PULSE_LAYERS; effect_index++) {
        effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            effect_state = NODE_BODY(effect);
            effect_state->ticks_remaining = 14;
            effect_state->total_ticks = 14;
            effect->update_callback = update_flickering_layer_sprite;
            register_node(effect, project_sprite_chain);
            layer_sprite = effect->sprite;
            layer_sprite->tpage_abr = BLEND_ADD_QUARTER;
            layer_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_pos = effect->position;
            effect_pos->x.v = source_pos->x.v;
            effect_pos->y.v = source_pos->y.v;
            effect_pos->z.v = source_pos->z.v - 0x320000;
            effect_pos->x.w.i +=
                direction_offsets.table.entries[FACING_DIRECTION(source_state->creature.facing)].x * 20;
            effect_pos->y.w.i +=
                direction_offsets.table.entries[FACING_DIRECTION(source_state->creature.facing)].y * 20;
            sprite = effect->sprite;
            sprite->scale_x = effect_index * 0x200 + 0x1C00;
            sprite->scale_y = effect_index * 0x200 + 0x1400;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->depth_bias = 0;
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
        }
    }
}
